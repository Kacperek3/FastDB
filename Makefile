CC = gcc
CFLAGS = -Wall -Wextra -g

SRC_DIR = src/engine

SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/BTree.c $(SRC_DIR)/DiskManager.c $(SRC_DIR)/Ram.c

OBJS = $(SRCS:.c=.o)

TARGET = database

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "----------------------------------------"
	@echo "Kompilacja zakończona sukcesem!"
	@echo "Uruchom bazę wpisując: ./$(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(SRC_DIR)/*.o $(TARGET) data.bin
	@echo "Usunięto pliki obiektowe, plik wykonywalny i starą bazę danych."
