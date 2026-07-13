CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -O2
SRC_DIR = src
OBJ_DIR = obj
BIN     = dac_sim

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

.PHONY: all clean run demo

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: all
	./$(BIN)

demo: all
	./$(BIN) --demo

clean:
	rm -rf $(OBJ_DIR) $(BIN) audit.log
