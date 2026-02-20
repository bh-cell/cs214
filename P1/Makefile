CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined

all: test memgrind

memgrind: memgrind.o mymalloc.o
	$(CC) $(CFLAGS) $^ -o $@

test: memtest.o mymalloc.o
	$(CC) $(CFLAGS) $^ -o $@

memgrind.o: memgrind.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

memtest.o: memtest.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

mymalloc.o: mymalloc.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o test memgrind
