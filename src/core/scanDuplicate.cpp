#include "core/scanDuplicate.h"
#include "core/scanTemp.h"      // formatSize()

#include <windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <cwctype>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <system_error>
#include <tuple>
#include <unordered_map>
#include <utility>

#ifndef FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS
#define FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS 0x00400000
#endif

namespace fs = std::filesystem;

namespace {

constexpr std::uintmax_t kQuickHashBytes = 4096;   // step 3 reads only this much of each file
constexpr std::uintmax_t kMinFileSize    = 1024;   // ignore files under 1 KB (they free almost no space)
constexpr std::size_t    kGroupsToShow   = 20;     // print the 20 groups that waste the most space

// ---------------------------------------------------------------------------
// Walk a folder and all its subfolders using a to-do list (stack) of folders.
// Calls onFile(path, size) for every normal file.
// If one folder vanishes or is locked, only that folder is skipped.
// ---------------------------------------------------------------------------
template <class OnFile>
void walkFiles(const fs::path& root, OnFile onFile) {
    std::vector<fs::path> pending{root};
    while (!pending.empty()) {
        const fs::path dir = std::move(pending.back());
        pending.pop_back();

        std::error_code ec;
        fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
        for (; !ec && it != fs::directory_iterator{}; it.increment(ec)) {
            const fs::path& p = it->path();

            WIN32_FILE_ATTRIBUTE_DATA info{};
            if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &info))
                continue;
            const DWORD attrs = info.dwFileAttributes;
            if (attrs & FILE_ATTRIBUTE_REPARSE_POINT)
                continue;                                   // never follow links/junctions
            if (attrs & FILE_ATTRIBUTE_DIRECTORY) {
                pending.push_back(p);
                continue;
            }
            if (attrs & (FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS))
                continue;                                   // cloud-only (e.g. OneDrive): reading it would download it

            const std::uintmax_t size =
                (static_cast<std::uintmax_t>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
            onFile(p, size);
        }
    }
}

// ---------------------------------------------------------------------------
// File ID: which file on disk a path points to.
// Two paths with the same ID are hard links (two names, one file).
// ---------------------------------------------------------------------------
using FileId = std::tuple<DWORD, DWORD, DWORD>;   // volume serial number, index high, index low

bool getFileId(const fs::path& file, FileId& id) {
    HANDLE h = CreateFileW(file.c_str(), FILE_READ_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    BY_HANDLE_FILE_INFORMATION info{};
    const bool ok = GetFileInformationByHandle(h, &info) != 0;
    CloseHandle(h);
    if (ok) id = {info.dwVolumeSerialNumber, info.nFileIndexHigh, info.nFileIndexLow};
    return ok;
}

// ---------------------------------------------------------------------------
// SHA-256 hashing with Windows' built-in crypto library (bcrypt).
// A hash is a 64-character "fingerprint" of a file's content:
// same content -> same hash; different content -> different hash.
// ---------------------------------------------------------------------------
class Sha256 {
public:
    Sha256() {
        if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&alg_, BCRYPT_SHA256_ALGORITHM, nullptr, 0)))
            alg_ = nullptr;
    }
    ~Sha256() {
        if (alg_) BCryptCloseAlgorithmProvider(alg_, 0);
    }
    Sha256(const Sha256&) = delete;
    Sha256& operator=(const Sha256&) = delete;

    // Hashes the first maxBytes of the file (0 = the whole file).
    // Returns 64 hex characters, or "" if the file can't be read (locked, no permission).
    std::string hashFile(const fs::path& file, std::uintmax_t maxBytes) {
        if (!alg_) return {};

        HANDLE h = CreateFileW(file.c_str(), GENERIC_READ,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (h == INVALID_HANDLE_VALUE) return {};

        BCRYPT_HASH_HANDLE hash = nullptr;
        bool ok = BCRYPT_SUCCESS(BCryptCreateHash(alg_, &hash, nullptr, 0, nullptr, 0, 0));

        std::uintmax_t left = (maxBytes == 0) ? std::numeric_limits<std::uintmax_t>::max() : maxBytes;
        while (ok && left > 0) {
            const DWORD want = static_cast<DWORD>(std::min<std::uintmax_t>(buffer_.size(), left));
            DWORD got = 0;
            if (!ReadFile(h, buffer_.data(), want, &got, nullptr)) { ok = false; break; }
            if (got == 0) break;                                       // end of file
            ok = BCRYPT_SUCCESS(BCryptHashData(hash, buffer_.data(), got, 0));
            left -= got;
        }

        unsigned char digest[32] = {};
        if (ok) ok = BCRYPT_SUCCESS(BCryptFinishHash(hash, digest, sizeof digest, 0));
        if (hash) BCryptDestroyHash(hash);
        CloseHandle(h);
        if (!ok) return {};

        static constexpr char hexDigits[] = "0123456789abcdef";
        std::string hex;
        hex.reserve(64);
        for (unsigned char b : digest) {
            hex += hexDigits[b >> 4];
            hex += hexDigits[b & 0xF];
        }
        return hex;
    }

private:
    BCRYPT_ALG_HANDLE alg_ = nullptr;
    std::vector<unsigned char> buffer_ = std::vector<unsigned char>(1 << 20);   // 1 MB, reused for every read
};

// ---------------------------------------------------------------------------
// Splits files into buckets by key (e.g. their hash) and keeps only
// buckets with 2 or more files. An empty key means "couldn't read": dropped.
// ---------------------------------------------------------------------------
template <class KeyFn>
std::vector<std::vector<fs::path>> splitByKey(const std::vector<fs::path>& files, KeyFn keyOf) {
    std::unordered_map<std::string, std::vector<fs::path>> buckets;
    for (const auto& f : files) {
        std::string key = keyOf(f);
        if (!key.empty()) buckets[std::move(key)].push_back(f);
    }

    std::vector<std::vector<fs::path>> groups;
    for (auto& [key, group] : buckets)
        if (group.size() >= 2) groups.push_back(std::move(group));
    return groups;
}

// "D" -> "D:\"   "D:" -> "D:\"   anything else is left as typed.
std::wstring normalizeFolderInput(std::wstring input) {
    if (input.size() == 1 && std::iswalpha(input[0]))
        input += L":\\";
    else if (input.size() == 2 && std::iswalpha(input[0]) && input[1] == L':')
        input += L'\\';
    return input;
}

// Prints one path. If the console can't show some character in the name,
// std::wcout stops working, so reset it and say so instead.
void printPath(const fs::path& p) {
    std::wcout << L"    " << p.wstring() << L"\n";
    if (!std::wcout) {
        std::wcout.clear();
        std::wcout << L"\n    (this name has characters the console can't show)\n";
    }
}

} // namespace

DuplicateScanResult findDuplicateFiles(const fs::path& root, std::uintmax_t minSizeBytes) {
    DuplicateScanResult result;
    if (minSizeBytes == 0) minSizeBytes = 1;    // all empty files are "equal" - not useful

    // Step 1: group by size. Only reads folder listings, so it's fast.
    std::unordered_map<std::uintmax_t, std::vector<fs::path>> bySize;
    walkFiles(root, [&](const fs::path& p, std::uintmax_t size) {
        ++result.filesScanned;
        if (size >= minSizeBytes) bySize[size].push_back(p);
    });

    Sha256 sha;
    std::set<FileId> seenFiles;

    for (auto& [size, sameSize] : bySize) {
        if (sameSize.size() < 2) continue;      // unique size -> no duplicate possible

        // Step 2: drop hard links (keep only the first name of each real file).
        std::vector<fs::path> realFiles;
        for (const auto& p : sameSize) {
            FileId id;
            if (getFileId(p, id) && seenFiles.insert(id).second)
                realFiles.push_back(p);
        }
        if (realFiles.size() < 2) continue;

        // Step 3: hash only the first 4 KB of each file.
        auto sameStartGroups = splitByKey(realFiles, [&](const fs::path& p) {
            return sha.hashFile(p, kQuickHashBytes);
        });

        for (auto& sameStart : sameStartGroups) {
            // Step 4: hash the whole file. Skipped for files of 4 KB or less,
            // because step 3 already read all of them.
            std::vector<std::vector<fs::path>> identical;
            if (size <= kQuickHashBytes)
                identical.push_back(std::move(sameStart));
            else
                identical = splitByKey(sameStart, [&](const fs::path& p) { return sha.hashFile(p, 0); });

            for (auto& files : identical) {
                DuplicateGroup g;
                g.fileSize = size;
                g.files = std::move(files);
                std::sort(g.files.begin(), g.files.end());
                result.totalWastedBytes += g.wastedBytes();
                result.groups.push_back(std::move(g));
            }
        }
    }

    std::sort(result.groups.begin(), result.groups.end(),
              [](const DuplicateGroup& a, const DuplicateGroup& b) { return a.wastedBytes() > b.wastedBytes(); });
    return result;
}

int scanDuplicate(std::wstring input) {
    const fs::path folder = normalizeFolderInput(std::move(input));

    std::error_code ec;
    if (!fs::is_directory(folder, ec)) {
        std::wcerr << L"Invalid folder!\n";
        return 1;
    }

    std::wcout << L"Scanning " << folder.wstring()
               << L" ... (a whole drive can take several minutes)\n";

    const DuplicateScanResult r = findDuplicateFiles(folder, kMinFileSize);

    const std::size_t shown = std::min(r.groups.size(), kGroupsToShow);
    for (std::size_t i = 0; i < shown; ++i) {
        const DuplicateGroup& g = r.groups[i];
        std::wcout << L"\n[" << (i + 1) << L"] " << g.files.size() << L" copies, "
                   << formatSize(g.fileSize) << L" each, "
                   << formatSize(g.wastedBytes()) << L" wasted:\n";
        for (const auto& f : g.files)
            printPath(f);
    }
    if (r.groups.size() > shown)
        std::wcout << L"\n... and " << (r.groups.size() - shown) << L" more groups.\n";

    std::wcout << L"\n===== TOTAL =====\n";
    std::wcout << L"Files scanned: " << r.filesScanned
               << L"   Duplicate groups: " << r.groups.size()
               << L"   Wasted: " << formatSize(r.totalWastedBytes) << L"\n";
    return 0;
}
