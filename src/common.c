#include "common.h"

void str_copy(char *dest, size_t dest_size, const char *src) {
    if (!dest || dest_size == 0) return;
    if (!src) {
        dest[0] = '\0';
        return;
    }
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

void str_trim(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' ||
                     isspace((unsigned char)s[n - 1]))) {
        s[--n] = '\0';
    }
    size_t start = 0;
    while (s[start] && isspace((unsigned char)s[start])) start++;
    if (start > 0) memmove(s, s + start, strlen(s + start) + 1);
}

bool read_line(char *buf, size_t size) {
    if (!fgets(buf, (int)size, stdin)) return false;
    str_trim(buf);
    return true;
}

bool read_int(const char *prompt, int *out) {
    char buf[MAX_LINE_LEN];
    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(buf, sizeof(buf))) return false;
    char *end = NULL;
    long v = strtol(buf, &end, 10);
    if (end == buf || *end != '\0') return false;
    *out = (int)v;
    return true;
}

bool read_double(const char *prompt, double *out) {
    char buf[MAX_LINE_LEN];
    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(buf, sizeof(buf))) return false;
    char *end = NULL;
    double v = strtod(buf, &end);
    if (end == buf || *end != '\0') return false;
    *out = v;
    return true;
}

bool read_string(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(buf, size)) return false;
    return buf[0] != '\0';
}
