CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined -lm

chatd: chatd.o user.o protocol.o
	$(CC) $(CFLAGS) $^ -o $@

chatd.o: chatd.c user.h
	$(CC) $(CFLAGS) -c chatd.c

user.o: user.c user.h
	$(CC) $(CFLAGS) -c user.c

protocol.o: protocol.c protocol.h
	$(CC) $(CFLAGS) -c protocol.c

clean:
	rm -f *.o chatd