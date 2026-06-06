/*
 * Developer : Sai
 * File      : main.c
 * Project   : Inverted File Index — Text Search System
 * Date      : 2026-01-01
 *
 * Usage:
 *   ./search index [-t <threads>] <file1> [file2 ...]
 *   ./search search <word>
 *   ./search delete
 */

#include "hash_table.h"
#include "index.h"
#include "search.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>

#define INDEX_FILE "index.dat"

/* ── Serialisation ───────────────────────────────────────────────────────── */
static void serialize(HashTable *ht, const char *path)
{
    FILE *fp = fopen(path, "wb");
    if (!fp) { perror("fopen serialize"); return; }

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *node = ht->buckets[i];
        while (node) {
            uint32_t wlen = (uint32_t)strlen(node->word);
            fwrite(&wlen, sizeof(wlen), 1, fp);
            fwrite(node->word, 1, wlen, fp);

            /* Count positions */
            uint32_t pcount = 0;
            FilePosition *fp2 = node->positions;
            while (fp2) { pcount++; fp2 = fp2->next; }
            fwrite(&pcount, sizeof(pcount), 1, fp);

            fp2 = node->positions;
            while (fp2) {
                uint32_t flen = (uint32_t)strlen(fp2->filename);
                fwrite(&flen, sizeof(flen), 1, fp);
                fwrite(fp2->filename, 1, flen, fp);
                fwrite(&fp2->position, sizeof(fp2->position), 1, fp);
                fp2 = fp2->next;
            }
            node = node->next;
        }
    }
    /* Sentinel */
    uint32_t sentinel = 0;
    fwrite(&sentinel, sizeof(sentinel), 1, fp);
    fclose(fp);
}

static HashTable *deserialize(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;

    HashTable *ht = ht_create();
    if (!ht) { fclose(fp); return NULL; }

    uint32_t wlen;
    while (fread(&wlen, sizeof(wlen), 1, fp) == 1 && wlen > 0) {
        char word[256] = {0};
        if (wlen >= sizeof(word)) { break; }
        { size_t _r = fread(word, 1, wlen, fp); (void)_r; }
        word[wlen] = '\0';

        uint32_t pcount;
        { size_t _r = fread(&pcount, sizeof(pcount), 1, fp); (void)_r; }

        for (uint32_t p = 0; p < pcount; p++) {
            uint32_t flen;
            { size_t _r = fread(&flen, sizeof(flen), 1, fp); (void)_r; }
            char fname[512] = {0};
            if (flen < sizeof(fname)) {
                { size_t _r = fread(fname, 1, flen, fp); (void)_r; }
                fname[flen] = '\0';
            } else {
                fseek(fp, flen, SEEK_CUR);
            }
            long pos;
            { size_t _r = fread(&pos, sizeof(pos), 1, fp); (void)_r; }
            ht_insert(ht, word, fname, pos);
        }
    }
    fclose(fp);
    return ht;
}

/* ── Thread pool for indexing ────────────────────────────────────────────── */
typedef struct {
    HashTable  *ht;
    char      **files;
    int         total_files;
    int        *counter;
    pthread_mutex_t *counter_lock;
} WorkerArg;

static void *worker_thread(void *arg)
{
    WorkerArg *wa = (WorkerArg *)arg;
    for (;;) {
        pthread_mutex_lock(wa->counter_lock);
        int idx = (*wa->counter)++;
        pthread_mutex_unlock(wa->counter_lock);
        if (idx >= wa->total_files) break;
        printf("[THREAD] Indexing: %s\n", wa->files[idx]);
        index_file(wa->ht, wa->files[idx]);
    }
    return NULL;
}

/* ── Elapsed time helper ─────────────────────────────────────────────────── */
static double elapsed_ms(struct timespec *start, struct timespec *end)
{
    return (double)(end->tv_sec  - start->tv_sec)  * 1000.0
         + (double)(end->tv_nsec - start->tv_nsec) / 1e6;
}

/* ── Main ────────────────────────────────────────────────────────────────── */
int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr,
            "Usage:\n"
            "  %s index [-t <threads>] <file...>\n"
            "  %s search <word>\n"
            "  %s delete\n", argv[0], argv[0], argv[0]);
        return EXIT_FAILURE;
    }

    const char *cmd = argv[1];

    /* ── delete ── */
    if (strcmp(cmd, "delete") == 0) {
        if (remove(INDEX_FILE) == 0)
            printf("Index '%s' deleted.\n", INDEX_FILE);
        else
            perror("delete");
        return EXIT_SUCCESS;
    }

    /* ── search ── */
    if (strcmp(cmd, "search") == 0) {
        if (argc < 3) { fprintf(stderr, "Usage: %s search <word>\n", argv[0]); return EXIT_FAILURE; }
        HashTable *ht = deserialize(INDEX_FILE);
        if (!ht) { fprintf(stderr, "No index found. Run 'index' first.\n"); return EXIT_FAILURE; }
        search_word(ht, argv[2]);
        ht_destroy(ht);
        return EXIT_SUCCESS;
    }

    /* ── index ── */
    if (strcmp(cmd, "index") == 0) {
        int n_threads = 4;
        int file_start = 2;

        if (argc > 3 && strcmp(argv[2], "-t") == 0) {
            n_threads  = atoi(argv[3]);
            file_start = 4;
        }
        if (n_threads < 1) n_threads = 1;

        int n_files = argc - file_start;
        if (n_files <= 0) { fprintf(stderr, "No files specified.\n"); return EXIT_FAILURE; }

        HashTable *ht = ht_create();
        if (!ht) { fprintf(stderr, "Out of memory\n"); return EXIT_FAILURE; }

        int counter = 0;
        pthread_mutex_t counter_lock = PTHREAD_MUTEX_INITIALIZER;

        WorkerArg wa;
        wa.ht           = ht;
        wa.files        = argv + file_start;
        wa.total_files  = n_files;
        wa.counter      = &counter;
        wa.counter_lock = &counter_lock;

        pthread_t *threads = malloc((size_t)n_threads * sizeof(pthread_t));
        if (!threads) { ht_destroy(ht); return EXIT_FAILURE; }

        struct timespec t_start, t_end;
        clock_gettime(CLOCK_MONOTONIC, &t_start);

        for (int i = 0; i < n_threads; i++)
            pthread_create(&threads[i], NULL, worker_thread, &wa);
        for (int i = 0; i < n_threads; i++)
            pthread_join(threads[i], NULL);

        clock_gettime(CLOCK_MONOTONIC, &t_end);
        printf("Indexed %d file(s) using %d thread(s) in %.2f ms\n",
               n_files, n_threads, elapsed_ms(&t_start, &t_end));

        serialize(ht, INDEX_FILE);
        printf("Index saved to '%s'\n", INDEX_FILE);

        free(threads);
        pthread_mutex_destroy(&counter_lock);
        ht_destroy(ht);
        return EXIT_SUCCESS;
    }

    fprintf(stderr, "Unknown command '%s'\n", cmd);
    return EXIT_FAILURE;
}
