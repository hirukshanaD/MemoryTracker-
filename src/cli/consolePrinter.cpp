#include <iostream>
#include "platform/WindowsDrive.h"



void consolePrinter(){
    
    std::cout << "=========================\n";
    std::cout << "   Smart Disk Cleaner\n";
    std::cout << "=========================\n";
    std::cout << "1. List Drives\n";
    std::cout << "2. Scan Directory\n";
    std::cout << "3. Find Large Files\n";
    std::cout << "4. Find Temporary Files\n";
    std::cout << "5. Find Duplicate Files\n";
    std::cout << "0. Exit\n";
    
}

void consolePrintDiskData(){
      std::vector<DiskInfo> disks = DisksDetails();

      if (disks.empty()) {
        std::wcout << L"No accessible drives found.\n";
        return;
      }
      for(const auto& data : disks)
      {

          std::wcout << data.root 
          << L"  type=" << data.type
                        << L"  label = " << data.label
                        << L"  fs = " << data.fs
                        << L"  total = " << data.total << L" GB"
                        << L"  free = " << data.free << L" GB\n";
       
      }
}

void scanDirview(){
   std::wcout << L"Enter folder path:(C:\\ , D:\\) "; 
    
}