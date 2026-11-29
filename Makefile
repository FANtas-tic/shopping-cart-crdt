# Makefile：在 Linux / Git Bash 下执行 make 即可编译
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11
TARGET  = cart
OBJS    = main.o version_vector.o cart_crdt.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: clean
