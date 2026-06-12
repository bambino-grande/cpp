#include "bmpOut.h"

int abelianChecker(int **data, int widht, int height){
    for(int i = 0; i < height; ++i){
        for(int j = 0; j < widht; ++j){
            if (data[i][j] >= 4)
                return 1;
        }
    }
    return 0;
}

void abelianSandpileModel(int **data, int itr, const char* directory, int frequency, int dataLength){
    int** tmp = nullptr;
    int maxX = 0, maxY  = 0, minY = data[0][1], minX = data[0][0];
    for (int i = 0; i < dataLength; i++)
    {
        if(data[i][0] > maxX)
            maxX = data[i][0];
        if(data[i][1] > maxY)
            maxY = data[i][1];
        if(data[i][0] < minX){
            minX = data[i][0];
        }
        if(data[i][1] < minY)
            minY = data[i][1];
    }
    int width = maxX - minX + 1;
    int height = maxY - minY + 1;
    
    int** field = new int*[height]();

    
    for (int i = 0; i < height; ++i)
        field[i] = new int[width]();


    for (int i = 0; i < dataLength; i++){
        int x = data[i][0] - minX;
        //std::cout << "x: " << x << "\n"; 
        int y = data[i][1] - minY;
        //std::cout << "y: " << y << "\n"; 
        field[y][x] = data[i][2];
    }    
    int flag = 0, placementX, placementY;
    if (itr == 0)
        flag = 1;
    int flagXmin, flagYmin, flagXmax, flagYmax;
    int numOfIterations = 0;
    create4BitBMP(width, height, field, directory, numOfIterations, minX, minY);
    numOfIterations++;
    while(abelianChecker(field,  width, height) && (itr > 0 || flag == 1)) 
    {
        flagXmin = 0;
        flagYmin = 0;
        flagXmax = 0;
        flagYmax = 0;
        int yStartr = minY;
        int xStartr = minX;
        for (int y = 0; y < height; y++){
            for(int x = 0; x < width; x++){
                if(field[y][x] >= 4){
                    placementX = x;
                    placementY = y;
                    if ((placementY + yStartr) == minY){    
                        flagYmin = 1;
                    }
                    if ((placementY + yStartr) == maxY){    
                        flagYmax = 1;
                    }
                    if ((placementX + xStartr) == maxX){
                        flagXmax = 1;
                    }
                    if ((placementX + xStartr) == minX){
                        flagXmin = 1;
                    }
                }
            }
        }
        //std::cout << flagXmax << " " << flagYmax << " " << flagXmin << " " << flagYmin << "\n";
        if (flagYmin == 1)
        {
            tmp = new int*[height+1];
            tmp[0] = new int[width]();    
            for(int i = 0; i < height; i++){
                tmp[i+1] = field[i]; 
            }
            
            delete[] field;
            field = new int*[height+1];                        
            for(int i = 0; i < height + 1; ++i)
                field[i] = tmp[i];
            
            minY = minY - 1;    
            delete[] tmp;
            height++;
            flagYmin = 1;
        }

        if (flagYmax == 1)
        {
            tmp = new int*[height+1];
            for(int i = 0; i < height; i++){
                tmp[i] = field[i];
            }
            tmp[height] = new int[width]();    
            
            delete[] field;
            field = new int*[height+1];                        
            for(int i = 0; i < height + 1; ++i)
                field[i] = tmp[i];
            
            maxY = maxY + 1;
            
            delete[] tmp;
            height++;
            flagYmax = 1;
        }
        if (flagXmax == 1)
        {
            tmp = new int*[height];
            for (int i = 0; i < height; ++i)
                tmp[i] = new int[width+1]();

            for(int i = 0; i < height; i++){
                for(int j = 0; j < width; j++)
                    tmp[i][j] = field[i][j]; 
                tmp[i][width] = 0;
            }
            for(int i = 0; i < height; ++i)
                delete[] field[i];    
            
            for(int i = 0; i < height; ++i)
                field[i] = tmp[i];
            delete[] tmp;
            maxX = maxX+1;
            width++;
            flagXmax = 1;
        }  
        if (flagXmin == 1)
        {
            tmp = new int*[height];
            for (int i = 0; i < height; ++i)
                tmp[i] = new int[width+1]();

            for(int i = 0; i < height; i++){
                tmp[i][0] = 0;
                for(int j = 0; j < width; j++)
                    tmp[i][j+1] = field[i][j]; 
            }
            for(int i = 0; i < height; ++i)
                delete[] field[i];    
            
            for(int i = 0; i < height; ++i)
                field[i] = tmp[i];
            delete[] tmp;
            minX = minX-1;
            width ++;
            flagXmin = 1;
        }

        tmp = new int*[height];
        for (int i = 0; i < height; ++i)
            tmp[i] = new int[width]();

        for(int i = 0; i < height; ++i)
            for(int j = 0; j < width; ++j)
            tmp[i][j] = field[i][j];

        for (int y = 0; y < height; y++){
            for(int x = 0; x < width; x++){
                if(field[y][x] >= 4){
                    tmp[y][x] = tmp[y][x] - 4;
                    tmp[y+1][x] += 1;
                    tmp[y-1][x] += 1;
                    tmp[y][x+1] += 1;
                    tmp[y][x-1] += 1;
                }
            }
        }

        for(int y = 0; y < height; y++){
            for(int x = 0; x < width; x++){
            }
        }
        for (int i = 0; i < height; ++i)
        {    
            delete[] field[i];
            field[i] = tmp[i];
        }
        delete[] tmp;
        if (frequency != 0){
            if (itr % frequency == 0){
                create4BitBMP(width, height, field, directory, numOfIterations, minX, minY);
                numOfIterations ++;
            }
        }
        itr --;
    }
    if(frequency == 0)
        create4BitBMP(width, height, field, directory, 1, minX, minY);
    
}