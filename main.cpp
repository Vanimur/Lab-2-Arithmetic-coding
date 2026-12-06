#include <iostream>
#include <cstring>
#include <cstdint>
using namespace std;

const unsigned long long TOP_VALUE = UINT32_MAX;
const unsigned long long FIRST_QTR = (TOP_VALUE + 1) / 4;  // четверть
const unsigned long long HALF = FIRST_QTR * 2;        // половина
const unsigned long long THIRD_QTR = FIRST_QTR * 3;        // три четверти

// разделение отрезков по частотноти
void build_borders(unsigned int frequency_table[256], unsigned int borders[257]) {
    borders[0] = 0;
    for (int i = 0; i < 256; i++){
        borders[i + 1] = borders[i] + frequency_table[i];
    }
}

void draw_interval(unsigned long long low, unsigned long long high) {
    int first = (int)(low * 50 / (TOP_VALUE + 1));
    int last = (int)(high * 50 / (TOP_VALUE + 1));

    cout << "  |";
    for (int i = 0; i < 50; i++) {
        if (i >= first && i <= last) cout << '#';
        else cout << '.';
    }
    cout << "|\n";

}

// сужаем интервал под символ
void reduce_interval(unsigned long long &low, unsigned long long &high, unsigned int borders[257], int symbol) {
    unsigned long long range = high - low + 1;
    unsigned long long total = borders[256];

    high = low + range * borders[symbol + 1] / total - 1;
    low  = low + range * borders[symbol] / total;

    cout << "\nSymbol '" << (char)symbol << "', " << borders[symbol]
         << " - " << borders[symbol + 1] << " from " << total << "\n";
    cout << "  before: low = " << low << ", high = " << high << "\n";

    draw_interval(low, high);
}

// упаковщик битов в записываемые байты
void write_bit(FILE* file, unsigned char &bit_buffer, int &count_bits, int bit) {
    bit_buffer = (bit_buffer << 1) | bit;
    count_bits++;

    if (count_bits == 8) {
        fputc(bit_buffer, file);
        bit_buffer = 0;
        count_bits = 0;
    }
}

int read_bit(FILE* file, unsigned char &bit_buffer, int &count_bits) {
    if (count_bits == 0) {
        int cur_byte = fgetc(file);
        if (cur_byte == EOF) return 0;      // после конца файла идут нули
        bit_buffer = (unsigned char)cur_byte;
        count_bits = 8;
    }
    count_bits--;
    return (bit_buffer >> count_bits) & 1;
}

// запись бита и всех отложенных битов
void bits_plus_follow(FILE* file, unsigned char &bit_buffer, int &count_bits, int bit, unsigned int &bits_to_follow) {
    write_bit(file, bit_buffer, count_bits, bit);
    while (bits_to_follow > 0) {
        write_bit(file, bit_buffer, count_bits, !bit);
        bits_to_follow--;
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

    FILE* output_file = fopen(output_name, "wb");
    if (output_file == NULL) {
        cout << "Can not create file " << output_name << "\n";
        fclose(input_file);
        return false;
    }

    unsigned int unique_count = 0;
    for (int i = 0; i < 256; i++) {
        if (frequency_table[i] > 0) unique_count++;
    }

    // заголовок файла: размер исходного, кол-во уникальных байтов, таблица частотности
    fwrite(&size, sizeof(unsigned int), 1, output_file);
    fwrite(&unique_count, sizeof(unsigned int), 1, output_file);
    for (int i = 0; i < 256; i++) {
        if (frequency_table[i] > 0) {
            unsigned char symbol = (unsigned char)i;
            fwrite(&symbol, 1, 1, output_file);
            fwrite(&frequency_table[i], sizeof(unsigned int), 1, output_file);
        }
    }

    // возврат коретки в читающем файле
    rewind(input_file);

    unsigned long long low = 0;
    unsigned long long high = TOP_VALUE;
    unsigned char bit_buffer = 0;
    int count_bits = 0;
    unsigned int bits_to_follow = 0;

    while ((cur_byte = fgetc(input_file)) != EOF) {
        reduce_interval(low, high, borders, cur_byte);

        // нормализация
        while (true) {
            if (high < HALF) { // интервал слева от половины
                bits_plus_follow(output_file, bit_buffer, count_bits, 0, bits_to_follow);
            } else if (low >= HALF) { // интервал справа от половины
                bits_plus_follow(output_file, bit_buffer, count_bits, 1, bits_to_follow);
                low -= HALF;
                high -= HALF;
            } else if (low >= FIRST_QTR && high < THIRD_QTR) { // интервал содержит половинку
                bits_to_follow++;           // бит пока неизвестен
                low -= FIRST_QTR;
                high -= FIRST_QTR;
            } else break;

            low = (low << 1); // сдвиг битов рабочего окна
            high = (high << 1) | 1;
        }

    }

    if (size > 0) {
        // два последних бита, для уточнения какого-то числа из последнего интервала
        bits_to_follow++;
        if (low < FIRST_QTR) bits_plus_follow(output_file, bit_buffer, count_bits, 0, bits_to_follow);
        else bits_plus_follow(output_file, bit_buffer, count_bits, 1, bits_to_follow);

        // добиваем последний байт нулями
        while (count_bits != 0) write_bit(output_file, bit_buffer, count_bits, 0);
    }

    long compressed_size = ftell(output_file);

    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;

    fclose(input_file);
    fclose(output_file);

    cout << "Success! Created file: " << output_name << "\n";
    cout << "Original file size: " << size << " byte\n";
    cout << "Compressed file size: " << compressed_size << " byte\n";
    cout << "Time: " << seconds << " sec\n";

    return true;

}

bool decode_file(const char* input_name, const char* output_name) {
    FILE* input_file = fopen(input_name, "rb");
    if (input_file == NULL) {
        cout << "Can not open file" << input_name << "\n";
        return false;
    }

    clock_t start = clock();

    unsigned int size = 0;
    unsigned int unique_count = 0;

    // чтение заголовка: кол-во символов в исходном фалйе, длина таблицы частот, таблица частот
    if (fread(&size, sizeof(unsigned int), 1, input_file) != 1 ||
        fread(&unique_count, sizeof(unsigned int), 1, input_file) != 1 ||
        unique_count > 256) {
        cout << "FIle povrezhden" << "\n";
        fclose(input_file);
        return false;
    }

    unsigned int frequency_table[256];
    for (int i = 0; i < 256; i++) frequency_table[i] = 0;

    unsigned long long sum = 0;
    for (unsigned int i = 0; i < unique_count; i++) {
        unsigned char symbol;
        unsigned int frequency;
        if (fread(&symbol, 1, 1, input_file) != 1 ||
            fread(&frequency, sizeof(unsigned int), 1, input_file) != 1) {
            cout << "File povrezhden: can not read frequency table" << "\n";
            fclose(input_file);
            return false;
        }

        // нулевая частота или повтор символа в таблице
        if (frequency == 0 || frequency_table[symbol] != 0) {
            cout << "File povrezhden: wrong frequency table" << "\n";
            fclose(input_file);
            return false;
        }
        frequency_table[symbol] = frequency;
        sum += frequency;
    }

    if (sum != size) {
        cout << "File povrezhden: wrong frequency table" << "\n";
        fclose(input_file);
        return false;
    }

    unsigned int borders[257];
    build_borders(frequency_table, borders);

    FILE* output_file = fopen(output_name, "wb");
    if (output_file == NULL) {
        cout << "Can not create file " << output_name << "\n";
        fclose(input_file);
        return false;
    }

    unsigned long long low = 0;
    unsigned long long high = TOP_VALUE;
    unsigned char bit_buffer = 0;
    int count_bits = 0;

    // первые 32 бита кода (окно чтения)
    unsigned long long value = 0;
    for (int i = 0; i < 32; i++) value = (value << 1) + read_bit(input_file, bit_buffer, count_bits);

    for (unsigned int i = 0; i < size; i++) {
        // перевод точки в шкалу таблицы частот
        unsigned long long range = high - low + 1;
        unsigned long long freq = ((value - low + 1) * borders[256] - 1) / range;

        // поиск символа, в отрезок которого попали
        int symbol = 0;
        while (borders[symbol + 1] <= freq) symbol++;

        fputc(symbol, output_file);

        // сужаем рабочий интервал
        reduce_interval(low, high, borders, symbol);

        // та же нормализация, что и при кодировании
        while (true) {
            if (high < HALF) {
                // ничего не вычитаем
            } else if (low >= HALF) {
                // убирает обработанный старший разряд
                low -= HALF;
                high -= HALF;
                value -= HALF;
            } else if (low >= FIRST_QTR && high < THIRD_QTR) {
                low -= FIRST_QTR;
                high -= FIRST_QTR;
                value -= FIRST_QTR;
            } else break;

            // сдвигаем читающее окно на 1 бит влево
            low = low << 1;
            high = (high << 1) | 1;

            // дочитываем освободившийся младший разряд
            value = (value << 1) + read_bit(input_file, bit_buffer, count_bits);
        }
    }

    fclose(input_file);
    fclose(output_file);

    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;

    cout << "Success! Created file: " << output_name << "\n";
    cout << "Time: " << seconds << " sec\n";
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
        if (length > 6 && strcmp(base_name + length - 6, ".arith") == 0) {
            base_name[length - 6] = '\0';
        }
        strcpy(output_name, "decoded_");
        strcat(output_name, base_name);
        decode_file(input_name, output_name);
    } else cout << "Error work type" << "\n";
    return 0;
}
