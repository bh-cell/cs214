CC = gcc
CFLAGS = -D_POSIX_C_SOURCE=200809L -g -std=c99 -Wall -fsanitize=address,undefined -lm

mysh: mysh.o arraylist.o command.o
	$(CC) $(CFLAGS) $^ -o $@

mysh.o: mysh.c arraylist.h command.h
	$(CC) $(CFLAGS) -c $<

arraylist.o: arraylist.c arraylist.h
	$(CC) $(CFLAGS) -c $<

command.o: command.c command.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o *.txt mysh