#include <iostream>
#include <cstring>
#include <cstdio>
#include <unordered_map>

struct TArgs{
    const char* input_path = nullptr;
    const char* output_path = nullptr;
    bool do_print = false;
    const char* stats = "10";
    const char* window_time = "0";
    const char* time_from = nullptr; 
    const char* time_to = nullptr;
};

void GetValue(const char* argv, const char*& argument) {
    const char* argv_value = strchr(argv, '=');
    if (argv_value != nullptr) {
        argument = argv_value+1;
    }
}

int GetInt(const char* arr) {
    if (arr == nullptr){
        return 0;
    }
    int result = 0;
    for (int i = 0; i < 3; i++){
        result = result * 10 + (arr[i] - '0');
    }
    return result;
}

int GetTime(const char* arr){
    int day, year, hour, minute, second, offset_hour, offset_minute;
    char month_str[4];
    sscanf(arr + 1, "%2d/%3s/%4d:%2d:%2d:%2d %d:%d",
           &day, month_str, &year, &hour, &minute, &second, &offset_hour, &offset_minute);
    const char* months[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    int month = -1;
    for (int i = 0; i < 12; ++i) {
        if (strcmp(months[i], month_str) == 0) {
            month = i;
            break;
        }
    }
    if (month == -1){
        return -1;
    }
    int days = 0;
    for (int y = 1970; y < year; ++y) {
        if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)){
            days += 366;
        } else {
            days += 365;
        }
    }
    static const int days_in_months[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int m = 0; m < month; m++) {
        if (m == 1 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
            days += 29;
        } else {
            days+= days_in_months[m];
        }
    }
    days += day - 1;
    int timestamp = days * 86400 + hour * 3600 + minute * 60 + second;
    timestamp -= offset_hour * 3600 + offset_minute *60;
    return timestamp;
}

bool isLogFormat(const char* arr){
    int length = strlen(arr);
    char* next = strchr(arr, ' ');
    if (next == nullptr){
        return false;
    }
    const char* example = " - - [";
    for (int i = 0; i < 6; i++){
        if (*next != example[i]){
            return false;
        }
        next += 1;
    }
    next = strchr(arr, ']');
    if (next == nullptr){
        return false;
    }
    if (*(next+2) != '"'){
        return false;
    }
    next = strchr(arr, '"');
    if (next == nullptr){
        return false;
    }
    return true;
}


void AnalyzeString(const char* arr, TArgs* args, FILE* input_file, FILE* output_file, std::unordered_map<int,int> window_time) {
    if (!isLogFormat(arr)){
        return;
    }
    char* time_start = strchr(arr, '[');
    char* time_end = strchr(arr, ']');
    long long current_timestamp;
    if (time_start && time_end && (time_end > time_start)) {
        int time_length = time_end - time_start - 1;
        char current_time[100];
        strncpy(current_time, time_start + 1, time_length);
        current_time[time_length] = '\0';
        current_timestamp = GetTime(current_time);
        if (current_timestamp == -1){
            return;
        }
    } else {
        return;
    }
    bool flag_start = args->time_from != nullptr;
    bool flag_end = args->time_to != nullptr;
    bool check = false;
    if (!flag_start && !flag_end){
        check = true;
    } else if (flag_start && !flag_end){
        check = current_timestamp >= GetInt(args->time_from);
    } else if (!flag_start && flag_end){
        check = current_timestamp <= GetInt(args->time_to);
    } else {
        check = current_timestamp >= GetInt(args->time_from) && current_timestamp <= GetInt(args->time_to);
    }
    if (check) {    
        if (strcmp(args->window_time, "0") != 0) {
            window_time[current_timestamp]++;
        }
        char* status_start = time_end + 3;
        while (*status_start != '"') {
            status_start++;
        }
        status_start += 2;
        char arr_status[3] = {};
        strncpy(arr_status, status_start, 3);
        int status = GetInt(arr_status);
        if (status >= 100 && status <= 599) {
            if (status >= 500) {
                fwrite(arr, 1, strlen(arr), output_file);
                if (args->do_print){
                    std::cout << arr << std::endl;
                }
            }
        } else {
            return;
        }
    } else {
        return;
    }
}

void AnalyzeTime(std::unordered_map<int, int> arr, const char* window_length) {
    int current_start = 0;
    long long counter = 0;
    int highest_start = 0;
    long long highest_amount = 0;
    int time = GetInt(window_length);
    for (int i = 1; i < arr.size() - 1; i++) {
        if (i-current_start > time) {
            if (counter > highest_amount) {
                highest_start = current_start;
                highest_amount = counter;
            }
            counter -= arr[current_start];
            current_start++;
        }
        counter += arr[i];
    }
    if (counter > highest_amount) {
        highest_start = current_start;
    }
    std::cout << highest_start << " " << highest_start+time << std::endl;
}

void AnalyzeData(FILE* input_file, FILE* output_file, TArgs* args) {
    char buffer[8192];
    char temp[8192] = {};
    int string_pos = 0;
    bool find_new_string = true;
    int last_timestamp = 0;
    int time_counter = 0;
    std::unordered_map<int,int> window_time;
    while (true) {
        size_t read = fread(buffer, 1, 8192, input_file);
        if (read == 0) {
            if (string_pos > 0) {
                temp[string_pos] = '\n';
                temp[string_pos+1] = '\0';
                AnalyzeString(temp, args, input_file, output_file, window_time);
                for (int l = 0; l < strlen(temp); l++){
                    temp[l] = '\0';
                }
            }
            break;
        }
        for (int i = 0; i < read; i++) {
            if (buffer[i] != '\n' && find_new_string) {
                find_new_string = false;
                temp[0] = buffer[i];
                string_pos = 1;
            } else if (buffer[i] != '\n' && !find_new_string) {
                temp[string_pos] = buffer[i];
                string_pos++;
            } else if (buffer[i] == '\n' && !find_new_string) {
                temp[string_pos] = '\n';
                temp[string_pos+1] = '\0';
                AnalyzeString(temp, args, input_file, output_file, window_time);
                for (int l = 0; l < strlen(temp); l++){
                    temp[l] = '\0';
                }
                find_new_string = true;
                string_pos = 0;
            }
        }
    }
    if (strcmp(args->window_time,"0") != 0){
        AnalyzeTime(window_time, args->window_time);
    }
}

void ViewFile (TArgs* args) {
    FILE* input_file = fopen(args->input_path, "r");
    if (!input_file) {
        std::cout << "Cannot open file" << std::endl;
        return;
    }
    FILE* output_file = nullptr;
    if (args->output_path != nullptr) {
        output_file = fopen(args->output_path, "w");
        if (!output_file) {
            std::cout << "Cannot open output file" << std::endl;
            fclose(input_file);
            return;
        }
    }
    AnalyzeData(input_file, output_file, args);
    fclose(input_file);
    if (args->output_path != nullptr) {
        fclose(output_file);
    }
}

int main(int argc, char** argv) {
    TArgs args;
    if (argc < 3){
        std::cout << "Wrong usage. Not enough arguments" << std::endl;
        return 1;
    }
    for (int i = 1; i < argc-1; i++) {
        if (strcmp(argv[i], "-o") == 0){
            if (i+1 < argc){
                args.output_path = argv[i+1];
                i++;
            } else {
                std::cout << "Wrong usage of output argument" << std::endl;
            }
        } else if (strstr(argv[i], "--output=") != nullptr) {
            GetValue(argv[i], args.output_path);
        } else if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--print") == 0) {
            args.do_print = true;
        } else if (strcmp(argv[i], "-s") == 0) {
            if (i+1 < argc) {
                args.stats = argv[i+1];
                i++;
            } else {
                std::cout << "Wrong usage of stats argument";
            }
        } else if (strstr(argv[i], "--stats=") != nullptr) {
            GetValue(argv[i], args.stats);
        } else if (strcmp(argv[i], "-w") == 0) {
            if (i+1 < argc) {
                args.window_time = argv[i+1];
                i++;
            } else {
                std::cout << "Wrong usage of window argument";
            }
        } else if (strstr(argv[i], "--window=") != nullptr) {
            GetValue(argv[i], args.window_time);
        } else if (strcmp(argv[i], "-f") == 0) {
            if (i+1 < argc) {
                args.time_from = argv[i+1];
                i++;
            } else {
                std::cout << "Wrong usage of from argument";
            }
        } else if (strstr(argv[i], "--from=") != nullptr) {
            GetValue(argv[i], args.time_from);
        } else if (strcmp(argv[i], "-t") == 0) {
            if (i+1 < argc) {
                args.time_to = argv[i+1];
                i++;
            } else {
                std::cout << "Wrong usage of to argument";
            }
        } else if (strstr(argv[i], "--to=") != nullptr) {
            GetValue(argv[i], args.time_to);
        } else {
            std::cout << "Wrong argument " << i;
        }
    }
    if (strstr(argv[argc-1], ".log") != nullptr) {
        args.input_path = argv[argc-1];
    } else {
        std::cout << "Wrong input file";
    }
    if (args.output_path == nullptr && args.window_time == "0") {
        std::cout << "No output file and no window time";
        return 1;
    }
    ViewFile(&args);
    return 0;
}