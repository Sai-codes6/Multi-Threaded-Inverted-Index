/*
 * Developer : Sai
 * File      : index.c
 * Project   : Inverted File Index — Text Search System
 * Date      : 2026-01-01
 */

#include "index.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>

/* Parse a single file, recording each word and its byte offset */
void index_file(HashTable *ht, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) { fprintf(stderr, "Cannot open '%s'\n", filename); return; }

    char    word[256];
    size_t  wlen = 0;
    long    word_start = 0;
    int     c;

    while ((c = fgetc(fp)) != EOF) {
        if (isalpha(c) || c == '_') {
            if (wlen == 0) word_start = ftell(fp) - 1;
            if (wlen < sizeof(word) - 1)
                word[wlen++] = (char)c;
        } else {
            if (wlen > 0) {
                word[wlen] = '\0';
                ht_insert(ht, word, filename, word_start);
                wlen = 0;
            }
        }
    }
    /* flush last word */
    if (wlen > 0) {
        word[wlen] = '\0';
        ht_insert(ht, word, filename, word_start);
    }
    fclose(fp);
}
