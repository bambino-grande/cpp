#include "Utils.h"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cpr/cpr.h>


bool jsonCheck(const std::string& day, const std::string& filename) {
    nlohmann::json root;
    std::ifstream file(filename);
    if (file) {
        file >> root;
    } else {
        return false;
    }
    if (root.contains("schedule") && root["schedule"].is_array()) {
        for (const auto& entry : root["schedule"]) {
            if (entry.contains("date") && entry["date"] == day) {
                return true;
            }
        }
    }
    return false;
}

nlohmann::json getRoutesForDay(const std::string& day) {
    const std::string fromStation = "c2";
    const std::string toStation   = "c25";

    auto response = cpr::Get(
        cpr::Url{"https://api.rasp.yandex.net/v3.0/search/"},
        cpr::Parameters{
            {"apikey", "9f9bfaf0-a86d-49a2-934c-643e8d13121c"},
            {"from", fromStation},
            {"to", toStation},
            {"date", day},
            {"transfers", "true"},
            {"format", "json"}
        }
    );

    if (response.status_code != 200) {
        throw std::runtime_error("API request failed with status code: " + std::to_string(response.status_code));
    }

    nlohmann::json apiResponse = nlohmann::json::parse(response.text);
    nlohmann::json filteredRoutes = nlohmann::json::array();
/*
    std::cout << "----------------------------------JJJJJJ-------------------------------------" << std::endl;
    std::ofstream outFile("dat.json");
    if (!outFile.is_open()) {
        throw std::runtime_error("Unable to open file for writing.");
    }
    outFile << apiResponse.dump(4);
    outFile.close();
    std::cout << "----------------------------------JJJJJJ-------------------------------------" << std::endl;
*/

    if (apiResponse.contains("segments") && apiResponse["segments"].is_array()) {
        for (const auto& seg : apiResponse["segments"]) {
            if (seg.contains("transfers") && seg["transfers"].is_array()) {
                std::cout << "pachimu ni rabotaet \n";
                size_t detailsCount = seg["transfers"].size();
                if (detailsCount <= 1) {
                    filteredRoutes.push_back(seg);
                }
            } else {
                filteredRoutes.push_back(seg);
            }
        }
    }

    nlohmann::json dayEntry;
    dayEntry["date"] = day;
    dayEntry["routes"] = filteredRoutes;

    if (apiResponse.contains("search"))
        dayEntry["search"] = apiResponse["search"];
    if (apiResponse.contains("pagination"))
        dayEntry["pagination"] = apiResponse["pagination"];
    if (apiResponse.contains("interval_segments"))
        dayEntry["interval_segments"] = apiResponse["interval_segments"];

    return dayEntry;
}


void jsonAddNewDay(const std::string& day, const std::string& filename) {
    nlohmann::json newDay = getRoutesForDay(day);
    nlohmann::json scheduleData;
    std::ifstream inFile(filename);
    if (inFile.is_open()) {
        inFile >> scheduleData;
        inFile.close();
    } else {
        scheduleData["schedule"] = nlohmann::json::array();
    }
    scheduleData["schedule"].push_back(newDay);
    std::ofstream outFile(filename);
    if (!outFile.is_open()) {
        throw std::runtime_error("Unable to open file for writing.");
    }
    outFile << scheduleData.dump(4);
    outFile.close();
}

void printJson(const std::string& day, const std::string& filename) {
    nlohmann::json root;
    std::ifstream file(filename);
    if (!file) {
        std::cout << "File " << filename << " not found." << std::endl;
        return;
    }
    file >> root;
    bool found = false;
    if (root.contains("schedule") && root["schedule"].is_array()) {
        for (const auto& entry : root["schedule"]) {
            if (entry.contains("date") && entry["date"] == day) {
                std::cout << entry.dump(4) << std::endl;
                found = true;
            }
        }
    }
    if (!found) {
        std::cout << "No entry for " << day << " found." << std::endl;
    }
}

std::string formatDuration(double seconds) {
    int hrs = static_cast<int>(seconds) / 3600;
    int mins = (static_cast<int>(seconds) % 3600) / 60;
    int secs = static_cast<int>(seconds) % 60;
    return std::to_string(hrs) + "h " + std::to_string(mins) + "m " + std::to_string(secs) + "s";
}

void prettyPrintJson(const std::string& day, const std::string& filename) {
    nlohmann::json root;
    std::ifstream file(filename);
    if (!file) {
        std::cout << "File " << filename << " not found." << std::endl;
        return;
    }
    file >> root;
    bool found = false;

    if (root.contains("schedule") && root["schedule"].is_array()) {
        for (const auto& entry : root["schedule"]) {
            if (entry.contains("date") && entry["date"] == day) {
                found = true;
                std::cout << "--------------------------------------------------------------------------------------------" << std::endl;
                std::cout << "Date: " << (entry.contains("date") ? entry["date"].get<std::string>() : "N/A") << std::endl;
                int routeNumber = 1;
                if (entry.contains("routes") && entry["routes"].is_array() && !entry["routes"].empty()) {
                    for (const auto& route : entry["routes"]) {
                        std::cout << "Route " << routeNumber++ << ":" << std::endl;
                        bool hasTransfers = (route.contains("has_transfers") && route["has_transfers"].is_boolean()) ? route["has_transfers"].get<bool>() : false;
                        if (!hasTransfers) {
                            std::string depTime = (route.contains("departure") && route["departure"].is_string())
                                                    ? route["departure"].get<std::string>() : "N/A";
                            std::string arrTime = (route.contains("arrival") && route["arrival"].is_string())
                                                    ? route["arrival"].get<std::string>() : "N/A";
                            double duration = (route.contains("duration") && route["duration"].is_number())
                                               ? route["duration"].get<double>() : 0;
                            std::string travelTime = formatDuration(duration);
                            std::string price = "";
                            if (route.contains("tickets_info") && route["tickets_info"].contains("places") &&
                                route["tickets_info"]["places"].is_array() && !route["tickets_info"]["places"].empty()) {
                                price = std::to_string(
                                    (route["tickets_info"]["places"][0].contains("price") &&
                                     route["tickets_info"]["places"][0]["price"].contains("whole") &&
                                     route["tickets_info"]["places"][0]["price"]["whole"].is_number_integer())
                                      ? route["tickets_info"]["places"][0]["price"]["whole"].get<int>()
                                      : 0
                                ) + " RUB";
                            }
                            std::string routeStr = "";
                            if (route.contains("from") && route.contains("to")) {
                                routeStr = (route["from"].contains("title") && route["from"]["title"].is_string()
                                            ? route["from"]["title"].get<std::string>() : "N/A")
                                           + " -> " +
                                           (route["to"].contains("title") && route["to"]["title"].is_string()
                                            ? route["to"]["title"].get<std::string>() : "N/A");
                            } else if (route.contains("details") && route["details"].is_array() && !route["details"].empty()) {
                                routeStr = ((route["details"][0].contains("from") &&
                                            route["details"][0]["from"].contains("title") &&
                                            route["details"][0]["from"]["title"].is_string())
                                               ? route["details"][0]["from"]["title"].get<std::string>() : "N/A")
                                           + " -> " +
                                           ((route["details"].back().contains("to") &&
                                            route["details"].back()["to"].contains("title") &&
                                            route["details"].back()["to"]["title"].is_string())
                                               ? route["details"].back()["to"]["title"].get<std::string>() : "N/A");
                            }
                            std::cout << "No transfer" << std::endl;
                            std::cout << "Departure: " << depTime << ", Arrival: " << arrTime << std::endl;
                            std::cout << "Overall Travel Time: " << travelTime << std::endl;
                            std::cout << "Price: " << price << std::endl;
                            std::cout << "Route: " << routeStr << std::endl;
                        } else {
                            // Маршрут с пересадками
                            if (route.contains("details") && route["details"].is_array() && !route["details"].empty()) {
                                // Общая информация
                                std::string overallDep = route["details"][0].contains("departure") ? route["details"][0]["departure"].get<std::string>() : "N/A";
                                std::string overallArr = route["details"].back().contains("arrival") ? route["details"].back()["arrival"].get<std::string>() : "N/A";
                                double overallDur = 0;
                                for (const auto& detail : route["details"]) {
                                    overallDur += (detail.contains("duration") && detail["duration"].is_number())
                                                   ? detail["duration"].get<double>() : 0;
                                }
                                std::string overallTravelTime = formatDuration(overallDur);
                                std::cout << "Overall Info:" << std::endl;
                                std::cout << "Departure: " << overallDep << ", Arrival: " << overallArr << std::endl;
                                std::cout << "Overall Travel Time: " << overallTravelTime << std::endl;
                                
                                // Детальный вывод по сегментам
                                int segNumber = 1;
                                for (const auto& detail : route["details"]) {
                                    bool isTransfer = (detail.contains("is_transfer") && detail["is_transfer"].is_boolean()
                                                       && detail["is_transfer"].get<bool>());
                                    if (isTransfer) {
                                        std::string transferCity = (detail.contains("transfer_point") && detail["transfer_point"].contains("title"))
                                                                     ? detail["transfer_point"]["title"].get<std::string>() : "N/A";
                                        std::cout << "---------------------------------------------\n";
                                        std::cout << "Transfer " << segNumber++ << ": Transfer at " << transferCity << std::endl;
                                        std::cout << "---------------------------------------------\n";
                                    } else {
                                        std::string segDep = (detail.contains("departure") && detail["departure"].is_string())
                                                               ? detail["departure"].get<std::string>() : "N/A";
                                        std::string segArr = (detail.contains("arrival") && detail["arrival"].is_string())
                                                               ? detail["arrival"].get<std::string>() : "N/A";
                                        double segDur = (detail.contains("duration") && detail["duration"].is_number())
                                                          ? detail["duration"].get<double>() : 0;
                                        std::string segTravelTime = formatDuration(segDur);
                                        std::string segRoute = "";
                                        if (detail.contains("from") && detail["from"].contains("title") &&
                                            detail.contains("to") && detail["to"].contains("title")) {
                                            segRoute = detail["from"]["title"].get<std::string>() + " -> " +
                                                       detail["to"]["title"].get<std::string>();
                                        }
                                        std::cout << "Segment " << segNumber++ << ":" << std::endl;
                                        std::cout << "Route: " << segRoute << std::endl;
                                        std::cout << "Departure: " << segDep << ", Arrival: " << segArr << std::endl;
                                        std::cout << "Segment Travel Time: " << segTravelTime << std::endl;
                                    }
                                }
                            }
                        }
                        std::cout << "--------------------------------------------------------------------------------------------" << std::endl;
                    }
                }
                break;
            }
        }
    }
    if (!found) {
        std::cout << "No entry for " << day << " found." << std::endl;
    }
}
