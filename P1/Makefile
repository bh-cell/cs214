CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined

all: test memgrind leakymemtest realmemgrind realmemtest

memgrind: memgrind.o mymalloc.o
	$(CC) $(CFLAGS) $^ -o $@

realmemgrind: real_malloc_memgrind.o
	$(CC) $(CFLAGS) $^ -o $@

real_malloc_memgrind.o: memgrind.c
	$(CC) $(CFLAGS) -DREALMALLOC -c $< -o $@

test: memtest.o mymalloc.o
	$(CC) $(CFLAGS) $^ -o $@

realmemtest: real_malloc_memtest.o
	$(CC) $(CFLAGS) $^ -o $@

real_malloc_memtest.o: memtest.c mymalloc.h
	$(CC) $(CFLAGS) -DREALMALLOC -c $< -o $@

leakymemtest: memtest_leak.o mymalloc.o
	$(CC) $(CFLAGS) $^ -o $@

memtest_leak.o: memtest.c mymalloc.h
	$(CC) $(CFLAGS) -DLEAK -c $< -o $@

memgrind.o: memgrind.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

memtest.o: memtest.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

mymalloc.o: mymalloc.c mymalloc.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o test memgrind leakymemtest realmemgrind realmemtest
