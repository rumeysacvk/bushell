CC := gcc
CFLAGS := -Wall -Wextra -pedantic

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:.c=.o)
HDRS := $(wildcard src/*.h)

.PHONY: default clean

default: bushell

bushell: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

src/%.o: src/%.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f bushell src/*.o
