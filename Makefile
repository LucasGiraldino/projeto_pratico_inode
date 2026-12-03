CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -ITAD -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -D_DARWIN_C_SOURCE
SRCS = main.c TAD/disco.c TAD/diretorio.c TAD/comandos.c TAD/relatorios.c TAD/exemplo.c
OBJS = $(SRCS:.c=.o)
TARGET = simulador_inode

HEADERS = TAD/tipos.h TAD/disco.h TAD/diretorio.h TAD/comandos.h TAD/relatorios.h TAD/exemplo.h

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) main.o TAD/*.o $(TARGET)

run: $(TARGET)
	./$(TARGET)

sample: $(TARGET)
	./$(TARGET) --sample

.PHONY: all clean run sample
