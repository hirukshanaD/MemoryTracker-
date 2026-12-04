#include <iostream>
#include "cli/consoleMenu.h"
#include "cli/consolePrinter.h"


int main(){
     int choice;
    while (true)
    {
        consolePrinter();
        std::cin>> choice;
        consoleMenu(choice);
        if(choice == 0) break;
    }
    
    return 0;
}