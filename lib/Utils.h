#pragma once

#include <string>
#include <nlohmann/json.hpp>

bool jsonCheck(const std::string& day, const std::string& filename = "data.json");

nlohmann::json getRoutesForDay(const std::string& day);

void jsonAddNewDay(const std::string& day, const std::string& filename = "data.json");

void printJson(const std::string& day, const std::string& filename = "data.json");

void prettyPrintJson(const std::string& day, const std::string& filename = "data.json");