#include <iostream>
#include <string>
#include "Utils.h"
#include <locale>
#include <Windows.h>
#include <fstream>

int main() {
    SetConsoleOutputCP(CP_UTF8);
    std::setlocale(LC_ALL, ".UTF8");
    while (true){
    std::cout << "Program Information:" << std::endl
        << "Enter exit to exit the program." << std::endl
        << "Enter a date in the format YYYY-MM-DD to retrieve the schedule for that day." << std::endl
        << "Enter clearcach to delete the cache." << std::endl;
    std::string travelDay;
    std::cin >> travelDay;
    if(travelDay == "exit"){
        break;
    }
    else if(travelDay == "clearcach"){
        if (remove("data.json") != 0)
            std::cout << "Error deleting file" << std::endl;
        else
            std::cout << "File deleted successfully!" << std::endl;
    }
    else{
        std::cout << "You have chosen to travel on " << travelDay << std::endl;
        try {
            if (jsonCheck(travelDay)) {
                std::cout << "The day exists in JSON." << std::endl;
                //printJson(travelDay, "data.json");
                //std::cout << "-----------------------------------------------------------------------------------------------------";
                prettyPrintJson(travelDay, "data.json");
            } else {
                jsonAddNewDay(travelDay);
                std::cout << "The day has been added to JSON." << std::endl;
                //printJson(travelDay, "data.json");     
                //std::cout << "-----------------------------------------------------------------------------------------------------";
                prettyPrintJson(travelDay, "data.json");  
            }
        } catch (const std::exception& ex) {
            std::cerr << "Error: " << ex.what() << std::endl;
        }
    }
    }
    return 0;
}
