CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
SRC = $(wildcard src/*.c)
TARGET = farmcare

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe