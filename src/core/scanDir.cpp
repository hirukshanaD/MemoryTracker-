#include <iostream>
#include <filesystem>
#include <iomanip>

namespace fs = std::filesystem;

int scanDir(std::wstring input){
    
    fs::path folder = input;

    if(!fs::exists(folder) || !fs::is_directory(folder)){
        std::wcerr << L"Invalid folder!\n";
        return 1;
    }

    std::error_code ec;

    for(const auto& entrty: fs::directory_iterator(
        folder,
        fs::directory_options::skip_permission_denied,
        ec)){
        std::cout<<"\n";
        std::error_code fileError;
        
        //if(!entrty.is_regular_file(fileError)){
         //   ec.clear();
          //  continue;
        //}

        auto size = entrty.file_size(fileError);

        //if (fileError) {
        //    ec.clear();
        //    continue;
        //}

         std::wcout << L"File: "
                   << entrty.path().filename().wstring()
                   << L"\n";

        std::wcout << L"Location: "
                   << entrty.path().wstring()
                   << L"\n";

        std::wcout << L"Size: "
                   << std::fixed << std::setprecision(2)
                   << size / (1024.0 * 1024.0)
                   << L" MiB\n\n";

    }
    return 0;
}