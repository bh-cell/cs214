CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined -lm

compare: compare.o fileset.o hashTable.o
	$(CC) $(CFLAGS) $^ -o $@

compare.o: compare.c fileset.h hashTable.h
	$(CC) $(CFLAGS) -c $<

hashTable.o: hashTable.c hashTable.h
	$(CC) $(CFLAGS) -c $<

fileset.o: fileset.c fileset.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o compare
