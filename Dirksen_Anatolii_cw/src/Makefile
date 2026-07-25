CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c11 -D_GNU_SOURCE
TARGET  = cw
SRCS    = cw.c functions.c text_io.c sentence_io.c

all: $(TARGET)

$(TARGET): $(SRCS)
	@$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

tests: $(TARGET)
	./tests.sh

clean:
	rm -rf cw cw.dSYM/