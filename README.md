# Inverted File Index — Text Search System

**Developer:** Sai  **Language:** C  **Threads:** POSIX pthread

## Build
```bash
make
```

## Usage
```bash
# Index files using 8 threads
./search index -t 8 file1.txt file2.txt file3.txt

# Search for a word
./search search hello

# Delete index
./search delete
```

## Architecture
- 4096-bucket hash table with per-bucket mutex locks
- djb2 hash with lowercase normalisation
- Thread pool with dynamic file assignment via mutex-protected counter
- Binary serialisation to `index.dat`
- Benchmark timing via `clock_gettime(CLOCK_MONOTONIC)`

## License
MIT
