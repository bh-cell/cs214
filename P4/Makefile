CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined -lm

chatd: chatd.o
	$(CC) $(CFLAGS) $^ -o $@

chatd.o: chatd.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o chatd