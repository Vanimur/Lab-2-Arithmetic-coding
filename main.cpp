#include <iostream>
#include <cstring>
using namespace std;

// разделение отрезков по частотноти
void build_borders(unsigned int frequency_table[256], unsigned int borders[257]) {
    borders[0] = 0;
    for (int i = 0; i < 256; i++){
        borders[i + 1] = borders[i] + frequency_table[i];
    }
}

bool encode_file(char* input_name, char* output_name) {
    FILE* input_file = fopen(input_name, "rb");
    if (input_file == NULL) {
        cout << "Can not open file " << input_name << "\n";
        return false;
    }

    clock_t start = clock();

    unsigned int size = 0;
    int cur_byte;

    unsigned int frequency_table[256];
    for (int i = 0; i < 256; i++) frequency_table[i] = 0;

    while ((cur_byte = fgetc(input_file)) != EOF) {
        frequency_table[cur_byte]++;
        size++;
    }

    unsigned int borders[257];
    build_borders(frequency_table, borders);


    return true;

}

int main()
{
    cout << "Enter mode work: \n";
    cout << "1 - Code \n";
    cout << "2 - Decode \n";
    cout << "Mode: ";


    int mode;
    cin >> mode;
    cin.ignore(10000, '\n');

    char input_name[256];
    char output_name[300];

    cout << "Enter file Name: ";
    cin.getline(input_name, 256);

    if (mode == 1) {
        strcpy(output_name, input_name);
        strcat(output_name, ".arith");
        encode_file(input_name, output_name);
    }
    else if (mode == 2) {
        char base_name[256];
        strcpy(base_name, input_name);
        int length = strlen(base_name);
        if (length > 5 && strcmp(base_name + length - 5, ".arith") == 0) {
            base_name[length - 5] = '\0';
        }
        strcpy(output_name, "decoded_");
        strcat(output_name, base_name);
    } else cout << "Error work type" << "\n";
    return 0;
}
