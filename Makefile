CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
LDFLAGS = -lm

SRCS = \
	src/main.c \
	src/common.c \
	src/list.c \
	src/hash_table.c \
	src/graph.c \
	src/heap.c \
	src/product.c \
	src/user.c \
	src/store.c \
	src/recommender.c \
	src/cli.c

TARGET = recommend

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LDFLAGS)

clean:
	rm -f $(TARGET) $(TARGET).exe
