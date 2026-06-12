#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>
#include <fstream>
#include <charconv>     //std::fromchars
#include <algorithm>



int isAllDigit(char *str) {
    int i = 0;
    while (str[i] != '\0') {
        if (isdigit(str[i]) == 0) {
            return 0;  // Строка содержит не только цифры
        }
        i++;
    }

    return 1;  // Если все символы — цифры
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
    int len_first = strlen(first);
    int len_second = strlen(second);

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

long convertToTimestamp(char *time) {
    struct tm tm_struct = {};
    int day = (time[0] - '0') * 10 + (time[1] - '0');
    char *month_str = &time[3];
    int year = (time[7] - '0') * 1000 + (time[8] - '0') * 100 + (time[9] - '0') * 10 + (time[10] - '0');
    int hour = (time[12] - '0') * 10 + (time[13] - '0');
    int minute = (time[15] - '0') * 10 + (time[16] - '0');
    int second = (time[18] - '0') * 10 + (time[19] - '0');

    int timezone_sign;
    if (time[21] == '-') {
        timezone_sign = -1;
    } else {
        timezone_sign = 1;
    }
    int time_zone = (time[22] - '0') * 10 + (time[23] - '0');


    int month = -1;
    if (stringCompare(month_str, "Jan") == 0) month = 0;
    else if (stringCompare(month_str, "Feb") == 0) month = 1;
    else if (stringCompare(month_str, "Mar") == 0) month = 2;
    else if (stringCompare(month_str, "Apr") == 0) month = 3;
    else if (stringCompare(month_str, "May") == 0) month = 4;
    else if (stringCompare(month_str, "Jun") == 0) month = 5;
    else if (stringCompare(month_str, "Jul") == 0) month = 6;
    else if (stringCompare(month_str, "Aug") == 0) month = 7;
    else if (stringCompare(month_str, "Sep") == 0) month = 8;
    else if (stringCompare(month_str, "Oct") == 0) month = 9;
    else if (stringCompare(month_str, "Nov") == 0) month = 10;
    else if (stringCompare(month_str, "Dec") == 0) month = 11;

    tm_struct.tm_mday = day;
    tm_struct.tm_mon = month;
    tm_struct.tm_year = year - 1900;
    tm_struct.tm_hour = hour;
    tm_struct.tm_min = minute;
    tm_struct.tm_sec = second;
    tm_struct.tm_isdst = -1;

    time_t timestamp = mktime(&tm_struct);

    timestamp = timestamp - (timezone_sign * time_zone);
    return timestamp;
}


void logParsing(char *mas, char output[5][512]) {
    int i = 0, j = 0;
    while (mas[i] != ' ') {
        output[0][j++] = mas[i++];
    }
    output[0][j] = '\0';
    i += 6;                    // for skiping ' - - [' part
    j = 0;
    while (mas[i] != ']') {
        output[1][j++] = mas[i++];
    }
    output[1][j] = '\0';

    i += 2;
    j = 0;
    while (mas[i] != '"') {
        output[2][j++] = mas[i++];
    }
    output[2][j] = '\0';

    i += 1;
    j = 0;
    while (mas[i] != '"') {
        output[3][j++] = mas[i++];
    }
    output[3][j] = '\0';
    i += 2;
    j = 0;
    while (mas[i] != ' ') {
        output[4][j++] = mas[i++];
    }
    output[4][j] = '\0';
}

void print(long starting_time, long ending_time, char *fileDirectory) {
    FILE *myFile;
    fopen_s(&myFile, fileDirectory, "r");
    if (myFile == nullptr) {
        std::cout << "write the right way";
        return;
    }
    const int BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, myFile)) {
        char mass[5][512];
        logParsing(buffer, mass);
        long log_Time = convertToTimestamp(mass[1]);
        if ((stringCompare(mass[4], "5") != 0) || (log_Time > ending_time) || (log_Time < starting_time))
            continue;
        for (int i = 0; i < 5; i++) {
            std::cout << mass[i] << " ";
        }
        std::cout <<"\n";
    }

}

void outPut(long starting_time, long ending_time, char *fileDirectory, char* writingDirectory) {
    std::ofstream file;
    if (writingDirectory != nullptr){
        char out[strlen(writingDirectory) + 5];
        for (int hh = 0; hh < strlen(writingDirectory); hh++){
            out[hh] = writingDirectory[hh];
        }
         out[strlen(writingDirectory)] = '.';
        out[strlen(writingDirectory) + 1] = 't';
        out[strlen(writingDirectory) + 2] = 'x';
        out[strlen(writingDirectory) + 3] = 't';
        out[strlen(writingDirectory) + 4] = '\0';
        file.open(out);
        }
    else
        file.open("output.txt");

    FILE *myFile;
    fopen_s(&myFile, fileDirectory, "r");
    if (myFile == nullptr) {
        std::cout << "write the right way";
        return;
    }
    const int BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, myFile)) {
        char mass[5][512];
        logParsing(buffer, mass);
        long log_Time = convertToTimestamp(mass[1]);
        if ((stringCompare(mass[4], "5") != 0) || (log_Time > ending_time) || (log_Time < starting_time))
            continue;
        for (int i = 0; i < 5; i++) {
            file << mass[i];
        }
        file << std::endl;
    }
    file.close();
    fclose(myFile);
}


std::vector<int> window(int num, int starting_time, int ending_time, char* fileDirectory){
    FILE *myFile;
    fopen_s(&myFile, fileDirectory, "r");
    if (myFile == nullptr) {
        std::cout << "write the right way";
        return {-1, -1};
    }
    int window_size1 = ending_time - starting_time + 1; 
    std::vector<int> windowww(window_size1);
    const int BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, myFile)) {
        char mass[5][512];
        logParsing(buffer, mass);
        long log_Time = convertToTimestamp(mass[1]);
        if (log_Time < starting_time || log_Time > ending_time){
            continue;
        }
        windowww[log_Time-starting_time] += 1;
    }
    int ans, tmp, start = starting_time, end = starting_time + num;
    for(int i = 0; i < std::min(num, (int)windowww.size()); i++)
        tmp += windowww[i];
    ans = tmp;
    for(int i = num; i < ending_time - starting_time + 1; i++)
    {
        tmp += windowww[i];
        tmp -= windowww[i - num];
        if (tmp > ans){
            ans = std::max(tmp, ans);
            start = starting_time + i - num;
            end = starting_time + i;
        }
    }
    fclose(myFile);
    int masss[2] = {start, end};
    std::vector<int> output;
    output.push_back(start);
    output.push_back(end);
    return output;
}


//stats part
struct Pair {
    int number;
    std::vector<char> character;
};

std::vector<char> turnToVector(char *a) {
    std::vector<char> ans;
    while (*a != '\0') {
        ans.push_back(*a);
        a++;
    }
    return ans;
}

bool comparePairs(const Pair &a, const Pair &b) {
    return a.number > b.number;
}
bool vectorCompare(std::vector<char> &a, std::vector<char> &b){
    if(a.size() != b.size()){
        return false;
    }
    for (int i = 0; i < a.size(); i++){
        if (a[i] != b[i]){
            return false;
        }
    }
    return true;
}
void stats(int num, long starting_time, long ending_time, char *fileDirectory) {
    std::vector<Pair> mas_dict;
    FILE *myFile;
    fopen_s(&myFile, fileDirectory, "r");
    if (myFile == nullptr) {
        std::cout << "write the right way";
        return;
    }
    const int BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    std::vector<char> vectorBuffer;
    while (fgets(buffer, BUFFER_SIZE, myFile)) {
        char mass[5][512];
        logParsing(buffer, mass);
        long log_Time = convertToTimestamp(mass[1]);
        if ((stringCompare(mass[4], "5") != 0) || (log_Time > ending_time) || (log_Time < starting_time))
            continue;
        int flag = 0;
        for (int i = 0; i < mas_dict.size(); i++) {
            vectorBuffer = turnToVector(mass[3]);
            if (vectorCompare(vectorBuffer, mas_dict[i].character)) {
                mas_dict[i].number += 1;
                flag = 1;
                break;
            }
        }
        if (flag == 0) {
            Pair p;
            p.number = 1;
            p.character = turnToVector(mass[3]);
            mas_dict.push_back(p);
        }
    }
    sort(mas_dict.begin(), mas_dict.end(), comparePairs);

    for (int gg = 0; gg < std::min(num, (int) mas_dict.size()); gg++) {
        std::cout << (gg + 1) << "th most common eror: ";  
        for(int j = 0; j < mas_dict[gg].character.size(); j++){
            std::cout << mas_dict[gg].character[j];
        }
        std::cout << "\n";
    }

    fclose(myFile);
}

void timingStart(long *startingTime, char* fileDirectory)
{
    FILE *myFile;
    fopen_s(&myFile, fileDirectory, "r");
    if (myFile == nullptr) {
        std::cout << "write the right way";
        return;
    }
    const int BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    fgets(buffer, BUFFER_SIZE, myFile);
    char mass[5][512];
    logParsing(buffer, mass);
    *startingTime = convertToTimestamp(mass[1]);
}


void timingEnd(long *endingTime, char* fileDirectory)
{
    FILE *myFile;
    fopen_s(&myFile, fileDirectory, "r");
    if (myFile == nullptr) {
        std::cout << "write the right way";
        return;
    }
    const int BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, myFile)) {
            char mass[5][512];
            logParsing(buffer, mass);
            *endingTime = convertToTimestamp(mass[1]);
        }
}


void parcingg(int argc, char *argv[]) {
    int checker[5] = {0, 0, 0, 0, 0};
    char *writing_directory = nullptr;
    char *fileDirectory;
    long starting_time = -1;
    long ending_time = -1;
    for (int i = 1; i < argc; i++) {
        //OUTPUT FILE DIRECTORY
        if ((stringCompare(argv[i], "--output=") == 0) || (stringCompare(argv[i], "-o=") == 0)) {
            if (checker[0] == 0) {
                checker[0] = 1;
                int placer = 0;
                while (placer < strlen(argv[i])) {
                    if ((argv[i][placer] == '=') && (placer + 1) < (strlen(argv[i]))) {
                        writing_directory = &argv[i][placer + 1];
                        break;
                    }
                    placer++;
                }
            } else {
                std::cout << "INPUT FILE DIRECTRY ONLY ONCE, PLS <3";
                return;
            }
        }
        else if ((stringCompare(argv[i], "-o") == 0 || stringCompare(argv[i], "--output") == 0) && (i + 1 < argc)) {
            if (checker[0] == 0) {
                checker[0] = 1;
                int v = i + 1;
                if (stringCompare(argv[v], "-") != 0)
                    writing_directory = argv[v];
            } 
            else {
                std::cout << "INPUT FILE DIRECTRY ONLY ONCE, PLS <3";
                return;
            }
            i+=1;
        }
            //end of the file directory part


            //start of the starting time part
        else if ((stringCompare(argv[i], "-f=") == 0) || (stringCompare(argv[i], "--from=") == 0)) {
            if (checker[1] == 0) {
                checker[1] = 1;
                int placer = 0;
                while (true) {
                    if (argv[i][placer] == '=') {
                        char *time_st;
                        time_st = &argv[i][placer + 1];
                        sscanf_s(time_st, "%ld", &starting_time);
                        break;
                    }
                    placer++;
                }
            } else {
                std::cout << "INPUT STARTING TIME ONLY ONCE, PLS <3";
                return;
            }
        }
        else if ((stringCompare(argv[i], "--from") == 0 || stringCompare(argv[i], "-f") == 0) && (i + 1 < argc)) {
            if (checker[1] == 0) {
                checker[1] = 1;
                int v = i + 1;
                sscanf_s(argv[v], "%ld", &starting_time);
            } else {
                std::cout << "INPUT STARTING TIME, PLS <3";
                return;
            }
            i+=1;
        }
            //end of the starting part time


        //starting of the ending time position
        else if ((stringCompare(argv[i], "-e=") == 0) || (stringCompare(argv[i], "--to=") == 0)) {
            if (checker[2] == 0) {
                checker[2] = 1;
                int placer = 0;
                while (true) {
                    if (argv[i][placer] == '=') {
                        char *time_st;
                        time_st = &argv[i][placer + 1];
                        sscanf_s(time_st, "%ld", &ending_time);
                        break;
                    }
                    placer++;
                }
            } else {
                std::cout << "INPUT ENDING TIME ONLY ONCE, PLS <3";
                return;
            }
        }
        else if ((stringCompare(argv[i], "--to") == 0 || stringCompare(argv[i], "-e") == 0) && (i + 1 < argc)) {
            if (checker[2] == 0) {
                checker[2] = 1;
                int v = i + 1;
                sscanf_s(argv[v], "%ld", &ending_time);

            } else {
                std::cout << "INPUT ENDING TIME ONLY ONCE, PLS <3";
                return;
            }
            i+=1;
        }
            //end of the ending time part

        else if (stringCompare(argv[i], "-") != 0) {
            fileDirectory = argv[i];
            checker[4] = 1;
        }
        else if ((stringCompare(argv[i], "-p") == 0 || stringCompare(argv[i], "--print") == 0)) {
            checker[3] = 1;
        }

    }

    if (starting_time == -1)
        timingStart(&starting_time, fileDirectory);

    if (ending_time == -1)
        timingEnd(&ending_time, fileDirectory);

    if (checker[4] == 0) {
        std::cout << "INPUT FILE DIRECTRY AND THE OUTPUT FILE DIRECTORY, PLS <3";
        return;
    }
    outPut(starting_time, ending_time, fileDirectory, writing_directory);

    if(checker[3] == 1){
        print(starting_time, ending_time, fileDirectory);
    }

    //!!!!!!!!!!!!!!!the main cicle!!!!!!!!!!!!!!!
    for (int i = 1; i < argc; i++) {
        if (stringCompare(argv[i], "-w=") == 0 || stringCompare(argv[i], "--window=") == 0) {
            int placer = 0;
            while (true) {
                if (argv[i][placer] == '=') {
                    char *num_ch;
                    num_ch = &argv[i][placer + 1];
                    if (isAllDigit(num_ch) == 1) {
                        int num;
                        sscanf_s(num_ch, "%d", &num);
                        std::vector<int> outt = window(num, starting_time, ending_time, fileDirectory);
                        std::cout << "window: ";
                        for (int hh = 0; hh < 2; hh++) {
                            std::cout << outt[hh] << " ";
                        }
                        std::cout << "\n";
                    }
                    break;
                }
                placer++;
            }
        }
        else if ((stringCompare(argv[i], "-w") == 0 || stringCompare(argv[i], "--window") == 0) && (i + 1 < argc)) {
            if (isAllDigit(argv[i + 1]) == 1) {
                int num;
                sscanf_s(argv[i + 1], "%d", &num);
                std::vector<int>outt = window(num, starting_time, ending_time, fileDirectory);
                std::cout << "window: ";
                for (int hh = 0; hh < 2; hh++)
                {
                    std::cout << outt[hh] << " ";
                }
                std::cout << "\n";
            }
        }
        else if (stringCompare(argv[i], "-s=") == 0 || stringCompare(argv[i], "--stats=") == 0) {
            int placer = 0;
            while (true) {
                if (argv[i][placer] == '=') {
                    char *num_ch;
                    num_ch = &argv[i][placer + 1];
                    if (isAllDigit(num_ch) == 1) {
                        int num;
                        sscanf_s(num_ch, "%d", &num);
                        stats(num, starting_time, ending_time, fileDirectory);
                    } else stats(10, starting_time, ending_time, fileDirectory);
                    break;
                }
                placer++;
            }
        }
        else if ((stringCompare(argv[i], "-s") == 0 || stringCompare(argv[i], "--stats") == 0) && (i + 1 < argc)) {

            if (isAllDigit(argv[i + 1]) == 1) {
                int num;
                sscanf_s(argv[i + 1], "%d", &num);
                stats(num, starting_time, ending_time, fileDirectory);
            } else stats(10, starting_time, ending_time, fileDirectory);
        } 
    }
}


int main(int argc, char *argv[]) {

    std::cout << "HELLO\n";

    parcingg(argc, argv);
    return 0;
}