CC := gcc
CFLAGS := -std=gnu99 -Wall -Wextra -O2 -pthread
TARGET := proj2

.PHONY: all clean

all: $(TARGET)

$(TARGET): proj2.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(TARGET) proj2.out
