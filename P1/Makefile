CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined

all: test

test: memtest.o mymalloc.o
	$(CC) $(CFLAGS) $^ -o $@

memtest.o: memtest.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

mymalloc.o: mymalloc.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o test
