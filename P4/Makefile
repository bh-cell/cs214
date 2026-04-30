CC = gcc
CFLAGS = -g -std=c99 -Wall -fsanitize=address,undefined -lm -pthread

all: chatd client_test

chatd: chatd.o user.o protocol.o
	$(CC) $(CFLAGS) $^ -o $@

client_test: client_test.o protocol.o
	$(CC) $(CFLAGS) $^ -o $@

chatd.o: chatd.c user.h
	$(CC) $(CFLAGS) -c chatd.c

client_test.o: client_test.c protocol.h
	$(CC) $(CFLAGS) -c client_test.c

user.o: user.c user.h
	$(CC) $(CFLAGS) -c user.c

protocol.o: protocol.c protocol.h
	$(CC) $(CFLAGS) -c protocol.c

clean:
	rm -f *.o chatd client_test