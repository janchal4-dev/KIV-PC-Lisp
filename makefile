CC      = gcc
CFLAGS  = -std=c89 -Wall -Wextra -pedantic -g
TARGET  = lisp.exe

SRCS = \
    main.c \
    environment.c \
    evaluation.c \
    gc.c \
    filereader.c \
    functions.c \
    lisp.c \
    list.c \
    parser.c \
    tokenizer.c

OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
