/*
 * Developer : Sai
 * File      : hash_table.h
 * Project   : Inverted File Index — Text Search System
 * Date      : 2026-01-01
 */

#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <pthread.h>
#include <stddef.h>

#define HASH_TABLE_SIZE 4096

typedef struct FilePosition {
    char              *filename;
    long               position;
    struct FilePosition *next;
} FilePosition;

typedef struct HashNode {
    char             *word;
    FilePosition     *positions;
    struct HashNode  *next;
} HashNode;

typedef struct {
    HashNode      *buckets[HASH_TABLE_SIZE];
    pthread_mutex_t locks[HASH_TABLE_SIZE];
} HashTable;

HashTable   *ht_create(void);
void         ht_insert(HashTable *ht, const char *word,
                       const char *filename, long position);
HashNode    *ht_search(HashTable *ht, const char *word);
void         ht_destroy(HashTable *ht);
unsigned int ht_hash(const char *word);

#endif /* HASH_TABLE_H */
