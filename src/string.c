/* string.c - Minimal string functions (no C library is linked) */
#include "string.h"

/* Return the number of characters before the terminating '\0'. */
size_t strlen(const char* str) {
    size_t len = 0;
    while (str[len]) {
        len++;
    }
    return len;
}

/* Compare two strings: < 0, 0 or > 0, like the standard strcmp. */
int strcmp(const char* str1, const char* str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return *(unsigned char*)str1 - *(unsigned char*)str2;
}

/* Copy src, including its '\0', into dest. dest must be large enough. */
char* strcpy(char* dest, const char* src) {
    char* original_dest = dest;
    while ((*dest++ = *src++));
    return original_dest;
}
