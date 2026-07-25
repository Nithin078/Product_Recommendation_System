#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

/* String / buffer limits */
#define MAX_NAME_LEN     64
#define MAX_CATEGORY_LEN 48
#define MAX_TAGS_LEN     128
#define MAX_LINE_LEN     256
#define MAX_HISTORY      50
#define DEFAULT_TOP_K    5

/* Interaction edge weights for co-occurrence graph */
#define SEARCH_WEIGHT    1.0
#define BUY_WEIGHT       3.0

/* Hybrid recommendation signal weights */
#define ALPHA_GRAPH      1.0
#define BETA_COLLAB      2.0
#define GAMMA_CATEGORY   0.5

/* Hash table default bucket count */
#define HASH_BUCKETS     64

/* Status codes */
typedef enum {
    STATUS_OK = 0,
    STATUS_ERR = -1,
    STATUS_NOT_FOUND = -2,
    STATUS_DUPLICATE = -3,
    STATUS_FULL = -4
} Status;

/* Safe string copy into fixed buffer */
void str_copy(char *dest, size_t dest_size, const char *src);

/* Trim trailing newline / whitespace in place */
void str_trim(char *s);

/* Read a full line from stdin into buf; returns false on EOF */
bool read_line(char *buf, size_t size);

/* Prompt and read an integer; returns false on parse failure */
bool read_int(const char *prompt, int *out);

/* Prompt and read a double */
bool read_double(const char *prompt, double *out);

/* Prompt and read a non-empty string into buf */
bool read_string(const char *prompt, char *buf, size_t size);

#endif /* COMMON_H */
