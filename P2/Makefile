CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined

compare: compare.o fileset.o
	$(CC) $(CFLAGS) $^ -o $@

compare.o: compare.c fileset.h
	$(CC) $(CFLAGS) -c $<

fileset.o: fileset.c fileset.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o compare
