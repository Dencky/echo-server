CC = gcc
CFLAGS = -std=c11 -D_GNU_SOURCE -Wall -Wextra -pedantic -g -MMD -MP -fsanitize=address,undefined

DIR = ./src/

app: main.o server.o net.o
	$(CC) $(CFLAGS) -o $@ $^

%.o: $(DIR)%.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f *.o *.d app

-include $(wildcard *.d)
