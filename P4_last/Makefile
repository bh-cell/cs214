CC = gcc
CFLAGS = -std=c99 -g -Wall -fsanitize=address

all: nimd

nimd: nimd.o match.o game.o protocol.o player.o
	$(CC) $(CFLAGS) $^ -o $@

nimd.o: nimd.c protocol.h match.h player.h
	$(CC) -c $(CFLAGS) $< -o $@

match.o: match.c match.h game.h protocol.h player.c player.h
	$(CC) -c $(CFLAGS) $< -o $@

game.o: game.c game.h
	$(CC) -c $(CFLAGS) $< -o $@

protocol.o: protocol.c protocol.h
	$(CC) -c $(CFLAGS) $< -o $@

player.o: player.c player.h
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f *.o nimd
