#include "cstring"

#include "lib/bmpOut.h"


int** parseTSV(char* filename, int *pointsNumber) {
    FILE *myFile;
    fopen_s(&myFile, filename, "r");
    if (myFile == nullptr){
        std::cout << "write the right way";
        return nullptr;
    }
    int **data = nullptr;
    int** temp;
    int cnt = 0;
    const int BUFFER_SIZE = 1024;
    char buffer[BUFFER_SIZE];
    
    while (fgets(buffer, BUFFER_SIZE, myFile))  {
        temp = new int*[cnt + 1];
        for (int i = 0; i < cnt; i++) {
            temp[i] = data[i];
        }
        temp[cnt] = new int[3];
        int mas[3] = {0};
        int i = 0, place = 0;

        while (buffer[i] != '\0' && place < 3) {
            if (buffer[i] == '\t' || buffer[i] == '\0' || buffer[i] == '\n') {
                place++;
                i++;
                continue;
            }
            mas[place] = mas[place] * 10 + (buffer[i] - '0');
            i++;
        }

        for (int j = 0; j < 3; j++) {
            temp[cnt][j] = mas[j];
        }
        delete[] data;

        data = new int*[cnt+1];
        for(int i = 0; i < cnt + 1; ++i)
            data[i] = temp[i];

        delete[] temp;
        
        cnt++;
    }

    *pointsNumber = cnt;
    fclose(myFile);
    return data;
}

int stringCompare(char *first, const char *second) {
    while (*first && (*first == *second)) {
        first++;
        second++;
    }
    if (*second == '\0') {
        return 0;
    }
    return *first - *second;
}

int reversestringCompare(char *first, const char *second) {
    int len_first = std::strlen(first);
    int len_second = std::strlen(second);

    int i = len_first - 1;
    int j = len_second - 1;

    while (i >= 0 && j >= 0 && first[i] == second[j]) {
        i--;
        j--;
    }
    if (i < 0 || j < 0) {
        return 0;
    }
    return first[i] - second[j];
}

void parcingg(int argc, char *argv[]) {
    char *writing_directory = nullptr;
    char *fileDirectory = nullptr;
    int iterations = 0;
    int frequenceOfIterations = 0;
    for (int i = 1; i < argc; i++) {
        //OUTPUT FILE DIRECTORY
        if ((stringCompare(argv[i], "-o") == 0 || stringCompare(argv[i], "--output") == 0) && (i + 1 < argc)) {
            i++;
            if (stringCompare(argv[i], "-") != 0)
                writing_directory = argv[i];
        }
        //end of the file directory part


        //start of the starting time part
        else if ((stringCompare(argv[i], "-i") == 0 || stringCompare(argv[i], "--input") == 0) && (i + 1 < argc)) {
            i++;
            if (stringCompare(argv[i], "-") != 0)
                fileDirectory = argv[i];
        }


        else if ((stringCompare(argv[i], "-m") == 0 || stringCompare(argv[i], "--max-iter") == 0) && (i + 1 < argc)) {
            i ++;
            if (stringCompare(argv[i], "-") != 0)
                sscanf_s(argv[i], "%i", &iterations);
        }
        
        else if ((stringCompare(argv[i], "-f") == 0 || stringCompare(argv[i], "--freq") == 0) && (i + 1 < argc)) {
            i ++;
            if (stringCompare(argv[i], "-") != 0)
                sscanf_s(argv[i], "%i", &frequenceOfIterations);
        }
    }
    //std::cout<<"sdsd";
    if (iterations < 0 || frequenceOfIterations < 0 || fileDirectory == nullptr)
        return;

    if (writing_directory == nullptr)
        writing_directory = (char*)"labwork3OutPutDirectory";
    
    int **data;
    int pointsCounter;
    data = parseTSV(fileDirectory, &pointsCounter);
    std::cout << writing_directory << "\n";
    std::cout << fileDirectory << "\n";
    std::cout << pointsCounter << "\n";
    std::cout << frequenceOfIterations << "\n";
    abelianSandpileModel(data, iterations, writing_directory, frequenceOfIterations, pointsCounter);
}


int main(int argc, char *argv[]) {
    parcingg(argc, argv);
    return 0;
}