#include <filesystem>
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <io.h>
namespace fs = std::filesystem;

std::wstring formatSize(uintmax_t bytes) {
    const wchar_t* units[] = {L"B", L"KB", L"MB", L"GB", L"TB" };
    double size = static_cast<double>(bytes);
    int i = 0;
    while ( size >= 1024 && i < 4){ size /= 1024; i++; }
    wchar_t buf[32];
    swprintf(buf, 32, L"%.2f %s", size, units[i]);
    return buf;
}


int scanTemp(){
   /* _setmode(_fileno(stdout), _O_U16TEXT); 
*/
    std::vector<fs::path> tempDirs;
    
    std::error_code ec;
    fs::path userTemp = fs::temp_directory_path(ec);
    if (!ec) {
        fs::path full = fs::canonical(userTemp, ec);
        tempDirs.push_back ( (ec)? userTemp:full);
    }

    tempDirs.push_back(L"C:\\Windows\\Temp");
    uintmax_t grandCount = 0, grandSize = 0;
    
    for(const auto& dir : tempDirs)
    {
        std::wcout << L"\n==== " << dir.wstring() << L"====\n";

        uintmax_t count = 0,total = 0;
        std:: error_code ec2;
        fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec2), end;

        if(ec2){
            std::wcout << L"Cannot open (try Run as Administrator)\n";
            continue;
        }

        for (; it != end; it.increment(ec2)) {
            if (ec2) { ec2.clear(); continue; } 

        std::error_code fe;
        if (!it->is_regular_file(fe)) continue;
        
        uintmax_t size = it->file_size(fe);
        if (fe) continue; 

        std::wcout << std::left << std::setw(12) << formatSize(size)
                       << it->path().filename().wstring() << L"\n";

        count++;
        total += size;
    }
        std::wcout << L"-----------------------------\n";
        std::wcout << L"Files: " << count << L"   Size: " << formatSize(total) << L"\n";
        grandCount += count;
        grandSize  += total;
}

    std::wcout << L"\n===== TOTAL =====\n";
    std::wcout << L"Files: " << grandCount << L"   Size: " << formatSize(grandSize) << L"\n";
    return 0;

}