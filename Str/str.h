//
// Created by DELL on 16/02/2026.
//

#ifndef TEST1_STR_H
#define TEST1_STR_H

#include <stdbool.h>
#include <stddef.h>

typedef char *String;   /**< Type specifier for the Dynamic String.*/

#define INVALID_POSITION ((size_t)-1)

/**
 * Create a Dynamic String with the given initializer.
 * @param init Initializing c_string to create a string.
 * @return String.
 */
String create_string(const char *init);

/**
 *
 * @param str String that need length.
 * @return Length of the string.
 */
size_t get_string_length(String str);

String reserve_string(size_t cap);

String copy_string(String str);

/**
 * Append a char to the given Dynaminc String.
 * @param dest Where to append the char.
 * @param c char that want to append.
 * @return String with new char
 */
String append_char_to_string(String dest, char c);
String append_cstr_to_string(String dest, const char *src);
String append_string_to_string(String dest, String src);
String insert_char_to_string(String dest, char c, size_t index);
String insert_cstr_to_string(String dest, const char *src, size_t index);
String insert_string_to_string(String dest, String src, size_t index);
String revers_string(String str);
String clear_string(String str);
String sub_string(String str, size_t start, size_t end);
bool is_empty_string(String str);
bool is_equal_string_cstr(String str, const char *cstr);
bool is_equal_string_string(String str1, String str2);
bool start_with(String str, const char *prefix);
size_t lfind(String str, char c);
size_t rfind(String str, char c);
String read_input(String str);
char pop_char(String str);
String pop_string(String str, size_t count);
void free_string(String str);

#endif //TEST1_STR_H