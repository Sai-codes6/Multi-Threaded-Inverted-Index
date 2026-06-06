/*
 * Developer : Sai
 * File      : search.c
 * Project   : Inverted File Index — Text Search System
 * Date      : 2026-01-01
 */

#include "search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void search_word(HashTable *ht, const char *word)
{
    HashNode *node = ht_search(ht, word);
    if (!node) {
        printf("Word '%s' not found in index.\n", word);
        return;
    }
    printf("Word: '%s'\n", node->word);

    /* Count results */
    int count = 0;
    FilePosition *fp = node->positions;
    while (fp) { count++; fp = fp->next; }
    printf("Found %d occurrence(s):\n", count);

    fp = node->positions;
    while (fp) {
        printf("  File: %-30s  Offset: %ld\n", fp->filename, fp->position);
        fp = fp->next;
    }
}
