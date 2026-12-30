#ifndef UART_LOGGING_H
#define UART_LOGGING_H
#define UART_BASE_ADDRESS (0xffffd00000000000ULL)
#include "utility.h"

//Source : https://support.arm.com/documentation/ddi0183/g/programmers-model/register-descriptions/flag-register--uartfr?lang=en
typedef struct {
    uint8_t clear_to_send : 1;
    uint8_t data_set_ready : 1;
    uint8_t data_carry_detect : 1;
    uint8_t uart_busy : 1;
    uint8_t recieve_fifo_empty : 1;
    uint8_t transmit_fifo_full : 1;
    uint8_t recieve_fifo_full : 1;
    uint8_t transmit_fifo_empty : 1;
    uint8_t ring_indicator : 1;
    uint16_t reserved : 7;

} uart_flag_register_t;

uart_flag_register_t get_uart_flag_register() {
    volatile char* uart_base = (char*)UART_BASE_ADDRESS;
    uart_flag_register_t* flag_register =  (uart_flag_register_t*)(&uart_base[0x18]);
    return *flag_register;
}

void write_uart_character(const char character) {
    volatile char* uart_base = (char*)UART_BASE_ADDRESS;
    uart_base[0] = character;
}

void initialize_uart() {
    write_uart_character('\r');
    write_uart_character('\n');
    write_uart_character('\r');
    write_uart_character('\n');
    write_uart_character('\r');
    write_uart_character('\n');
    write_uart_character('\r');
    write_uart_character('\n');
}

void write_uart_string(char* string) {
    while (*string) {
        write_uart_character(*string);
        string++;
    }
}

void write_uart_new_line() {
    write_uart_character('\r');
    write_uart_character('\n');
}

void log_string(char* string, bool new_line) {
    if (NULL == string) {
        return;
    }

    write_uart_string(string);
    if (!new_line) {
        return;
    }
    write_uart_new_line();

}

void log_number(uint64_t number, bool new_line, bool use_hex) {
    char string[12];
    memset(string, '\0', sizeof(string));
    if (!use_hex) {
        integer_to_string(string, number);
        log_string(string, new_line);
        return;
    }

    string[0] = '0';
    string[1] = 'x';
    integer_to_hex_string(string+2, number);
    log_string(string, new_line);
}


void log_file_line_string(int32_t line, char* file_name, char* string, bool new_line) {
    if (NULL == file_name || NULL == string) {
        return;
    }
    char line_string[10];
    memset(line_string, '\0', sizeof(line_string));
    integer_to_string(line_string, line);
    write_uart_string("Line: ");
    write_uart_string(line_string);
    write_uart_string("   File Name: ");
    write_uart_string(file_name);
    write_uart_string(" = ");
    write_uart_string(string);
    if (!new_line) {
        return;
    }
    write_uart_new_line();

}

void log_file_line_number(int32_t line, char* file_name, uint64_t number, bool new_line, bool use_hex) {

    if (NULL == file_name) {
        return;
    }

    char string[12];
    memset(string, '\0', sizeof(string));
    if (!use_hex) {
        integer_to_string(string, number);
        log_file_line_string(line, file_name, string, new_line);
        return;
    }

    string[0] = '0';
    string[1] = 'x';
    integer_to_hex_string(string+2, number);
    log_file_line_string(line, file_name, string, new_line);
}


#define LOG_STRING(string) log_string(string, false);

#define LOG_NEWLINE_STRING(string) log_string(string, true);

#define LOG_NUMBER(number) log_number(number, false, false);

#define LOG_NEWLINE_NUMBER(number) log_number(number, true, false);

#define LOG_HEX(number) log_number(number, false, true);

#define LOG_NEWLINE_HEX(number) log_number(number, true, true);


#define LOG_LINE_STRING(string) log_file_line_string(__LINE__, __FILE__, string, false);

#define LOG_LINE_NEWLINE_STRING(string) log_file_line_string(__LINE__, __FILE__, string, true);

#define LOG_LINE_NUMBER(number) log_file_line_number(__LINE__, __FILE__, number, false, false);

#define LOG_LINE_NEWLINE_NUMBER(number) log_file_line_number(__LINE__, __FILE__, number, true, false);

#define LOG_LINE_HEX(number) log_file_line_number(__LINE__, __FILE__, number, false, true);

#define LOG_LINE_NEWLINE_HEX(number) log_file_line_number(__LINE__, __FILE__, number, true, true);


#endif