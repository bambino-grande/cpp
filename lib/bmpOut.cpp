#include "bmpOut.h"

#pragma pack(push,1)
struct BMPFileHeader {
    uint16_t fileType{0x4D42};  
    uint32_t fileSize;          
    uint16_t reserved1{0};      
    uint16_t reserved2{0};     
    uint32_t offsetData;
};

struct BMPInfoHeader {
    uint32_t size{40};
    uint32_t width;
    uint32_t height;
    uint16_t planes{1};
    uint16_t bitCount{4};
    uint32_t compsression{0}; 
    uint32_t sizeImage;
    uint32_t xPixelsPerMeter{0};
    uint32_t yPixelsPerMeter{0};
    uint32_t colorsUsed{5};
    uint32_t colorsImportant{5};
};

#pragma pack(pop)

void create4BitBMP(int width, int height, int** field, const char* directory, int iteration, int minX, int minY) {
    std::filesystem::create_directory(directory);
    BMPFileHeader fileHeader;
    BMPInfoHeader infoHeader;
    uint32_t palette[] = {0x00FFFFFF, 0x0000FF00, 0x00FF00FF, 0x00FFFF00, 0x00000000};
    infoHeader.height = height;
    infoHeader.width = width;
    int padding = (4 - (((width + 1)/ 2) % 4)) % 4;
    infoHeader.sizeImage = ((width + 1)/ 2 + padding) * height;
    fileHeader.fileSize = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader) + sizeof(palette) + infoHeader.sizeImage;
    fileHeader.offsetData = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader) + sizeof(palette);


    char fileName[512];
    sprintf(fileName, "%s/%d.bmp", directory, iteration); 

    std::ofstream file(fileName, std::ios::binary);
    file.write((char*)(&fileHeader), sizeof(fileHeader));
    file.write((char*)(&infoHeader), sizeof(infoHeader));

    for (int i = 0; i < 5; ++i) {
        file.write((char*)(&palette[i]), sizeof(palette[i]));
    }

    uint8_t palettaCollor1 = 0;
    uint8_t palettaCollor2 = 0;
    int cnt = 0;
    
    for (int y = 0; y < height; ++y) {
        cnt = 0;
        for (int x = 0; x < width; x += 2) {
            uint8_t byte = 0;
            palettaCollor1 = field[y][x];
            palettaCollor2 = 0;

            if (x+1 < width)
                palettaCollor2 = field[y][x+1];
            if (palettaCollor1 >= 4)
                palettaCollor1 = 4;
            if (palettaCollor2 >= 4)
                palettaCollor2 = 4;
            byte |= (palettaCollor2) & 0b00001111;
            byte |= (palettaCollor1 << 4);  
            cnt += 1; 
            file.write((char*)(&byte), sizeof(byte));
        }
        for (int i = 0; i < padding; ++i)
            file.put(0);
    }
    file.close();
}