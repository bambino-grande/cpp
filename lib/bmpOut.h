#pragma once
#include <cinttypes>
#include <iostream>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
void create4BitBMP(int width, int height, int **field, const char* directory, int iteration, int minX, int minY);
void abelianSandpileModel(int **data, int itr, const char* directory, int frequency, int dataLength);