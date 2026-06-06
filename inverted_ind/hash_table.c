/*
 * Developer : Sai
 * File      : hash_table.c
 * Project   : Inverted File Index — Text Search System
 * Date      : 2026-01-01
 */

#include "hash_table.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

/* ── djb2 hash with lowercase normalisation ──────────────────────────────── */
unsigned int ht_hash(const char *word)
{
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*word++) != '\0')
        hash = ((hash << 5) + hash) + (unsigned long)tolower(c);
    return (unsigned int)(hash % HASH_TABLE_SIZE);
}

/* ── Allocate and initialise the hash table ──────────────────────────────── */
HashTable *ht_create(void)
{
    HashTable *ht = calloc(1, sizeof(HashTable));
    if (!ht) return NULL;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->buckets[i] = NULL;
        pthread_mutex_init(&ht->locks[i], NULL);
    }
    return ht;
}

/* ── Insert (or update) a word/position record ───────────────────────────── */
void ht_insert(HashTable *ht, const char *word,
               const char *filename, long position)
{
    /* Lowercase copy of word for canonical storage */
    char lower[256];
    size_t i = 0;
    while (i < sizeof(lower) - 1 && word[i]) {
        lower[i] = (char)tolower((unsigned char)word[i]);
        i++;
    }
    lower[i] = '\0';

    unsigned int idx = ht_hash(lower);
    pthread_mutex_lock(&ht->locks[idx]);

    /* Search for existing node */
    HashNode *node = ht->buckets[idx];
    while (node) {
        if (strcmp(node->word, lower) == 0) {
            /* Append FilePosition */
            FilePosition *fp = malloc(sizeof(FilePosition));
            if (fp) {
                fp->filename = strdup(filename);
                fp->position = position;
                fp->next     = node->positions;
                node->positions = fp;
            }
            pthread_mutex_unlock(&ht->locks[idx]);
            return;
        }
        node = node->next;
    }

    /* New node */
    HashNode *new_node = malloc(sizeof(HashNode));
    if (!new_node) { pthread_mutex_unlock(&ht->locks[idx]); return; }
    new_node->word = strdup(lower);
    new_node->next = ht->buckets[idx];
    ht->buckets[idx] = new_node;

    FilePosition *fp = malloc(sizeof(FilePosition));
    if (fp) {
        fp->filename    = strdup(filename);
        fp->position    = position;
        fp->next        = NULL;
        new_node->positions = fp;
    } else {
        new_node->positions = NULL;
    }

    pthread_mutex_unlock(&ht->locks[idx]);
}

/* ── Search for a word; returns the HashNode or NULL ─────────────────────── */
HashNode *ht_search(HashTable *ht, const char *word)
{
    char lower[256];
    size_t i = 0;
    while (i < sizeof(lower) - 1 && word[i]) {
        lower[i] = (char)tolower((unsigned char)word[i]);
        i++;
    }
    lower[i] = '\0';

    unsigned int idx = ht_hash(lower);
    pthread_mutex_lock(&ht->locks[idx]);

    HashNode *node = ht->buckets[idx];
    while (node) {
        if (strcmp(node->word, lower) == 0) {
            pthread_mutex_unlock(&ht->locks[idx]);
            return node;
        }
        node = node->next;
    }
    pthread_mutex_unlock(&ht->locks[idx]);
    return NULL;
}

/* ── Free all memory ─────────────────────────────────────────────────────── */
void ht_destroy(HashTable *ht)
{
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        pthread_mutex_lock(&ht->locks[i]);
        HashNode *node = ht->buckets[i];
        while (node) {
            FilePosition *fp = node->positions;
            while (fp) {
                FilePosition *nfp = fp->next;
                free(fp->filename);
                free(fp);
                fp = nfp;
            }
            HashNode *nnode = node->next;
            free(node->word);
            free(node);
            node = nnode;
        }
        pthread_mutex_unlock(&ht->locks[i]);
        pthread_mutex_destroy(&ht->locks[i]);
    }
    free(ht);
}
