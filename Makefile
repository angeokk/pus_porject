CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -Wpedantic -O2
CFLAGS  += -Iinclude

LIB_SRC := src/pus_hex.c src/pus_pec.c src/pus_tc.c src/pus_tm.c src/pus_app.c
BUILD   := build

.PHONY: all test clean

all: $(BUILD)/pus_app

$(BUILD)/pus_app: src/main.c $(LIB_SRC) include/pus.h | $(BUILD)
	$(CC) $(CFLAGS) -o $@ src/main.c $(LIB_SRC)

$(BUILD)/test_pus: tests/test_pus.c $(LIB_SRC) include/pus.h | $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/test_pus.c $(LIB_SRC)

test: $(BUILD)/test_pus
	./$(BUILD)/test_pus

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
