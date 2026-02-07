# Makefile for storage manager assignment

CC = gcc
CFLAGS = -Wall -Wextra -std=c99
TARGET = test_assign1

# Source files
SRCS = test_assign1_1.c storage_mgr.c dberror.c

# Object files
OBJS = $(SRCS:.c=.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
