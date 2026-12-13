#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// A set of files that all have exactly the same content.
struct DuplicateGroup {
    std::uintmax_t fileSize = 0;                    // size of each file in the group
    std::vector<std::filesystem::path> files;       // 2 or more identical files

    // Space you'd get back by keeping one copy and deleting the rest.
    std::uintmax_t wastedBytes() const { return fileSize * (files.size() - 1); }
};

struct DuplicateScanResult {
    std::vector<DuplicateGroup> groups;             // most wasted space first
    std::uintmax_t filesScanned = 0;
    std::uintmax_t totalWastedBytes = 0;
};

// Finds files with identical content in a folder and all its subfolders.
//
// Method (each step only looks at files that survived the step before):
//   1. Group files by size         - files with a unique size can't have a copy
//   2. Drop hard links             - two names for one file on disk aren't real copies
//   3. Hash the first 4 KB         - cheap, rules out most same-size files
//   4. Hash the whole file         - SHA-256; same hash = same content
//
// Files smaller than minSizeBytes are ignored (empty files are always ignored).
DuplicateScanResult findDuplicateFiles(const std::filesystem::path& root,
                                       std::uintmax_t minSizeBytes = 1);

// Menu option 5: scans the folder the user typed and prints the results.
// Accepts "D", "D:" or "D:\" for a whole drive.
int scanDuplicate(std::wstring input);
