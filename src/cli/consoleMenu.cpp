#include <iostream>
#include "cli/consolePrinter.h"
#include "core/scanDir.h"
#include "core/scanTemp.h"
#include "core/scanDuplicate.h"


void consoleMenu(int num){
    std::wstring input;
    switch (num)
    {
    case 1:
        std::cout<<"List Drives..."<<std::endl;
        consolePrintDiskData();
        break;
    
    case 2:
        std::cout<<"Scan Directory..."<<std::endl;
        std::wcout << L"Enter folder path:(C:\\ , D:\\) ";         
        std::getline(std::wcin >> std::ws, input);
        std::wcout << L"Received path: [" << input << L"]\n";
        scanDir(input);
        break;

    case 3:
        std::cout<<"Find Large Files..."<<std::endl;
        break;
        
    case 4:
        std::cout<<"Find Temporary Files..."<<std::endl;
        scanTemp();
        break;
        
    case 5:
        std::cout<<"Find Duplicate Files..."<<std::endl;
        std::wcout << L"Enter folder path:(C:\\ , D:\\) ";
        std::getline(std::wcin >> std::ws, input);
        scanDuplicate(input);
        break;    

    case 0:
        std::cout<<"Exit..."<<std::endl;
        break;

    default:
        std::cout<<""<<std::endl;
        break;
    }
    
}