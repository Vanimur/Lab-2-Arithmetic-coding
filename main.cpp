#include <iostream>
#include <cstring>
using namespace std;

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
        encodeFile(input_name, output_name);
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
        decode_file(input_name, output_name);
    } else cout << "Error work type" << "\n";
    return 0;
}
