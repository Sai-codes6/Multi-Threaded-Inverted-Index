# Developer : Sai
# Project   : Inverted File Index
CC     = gcc
CFLAGS = -Wall  -std=gnu99 -D_GNU_SOURCE -g -O2
LDLIBS = -lpthread
SRCS   = main.c hash_table.c index.c search.c
TARGET = search

.PHONY: all clean
all: $(TARGET)
$(TARGET): $(SRCS) hash_table.h index.h search.h
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)
clean:
	rm -f $(TARGET) *.o index.dat
