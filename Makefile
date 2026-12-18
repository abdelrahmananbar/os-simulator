CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS = $(shell pkg-config --libs gtk+-3.0)

BUILD = build

all: $(BUILD)/os-sim-cli $(BUILD)/os-sim $(BUILD)/threads

cli: $(BUILD)/os-sim-cli

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/os.o: src/os.c src/os.h | $(BUILD)
	$(CC) $(CFLAGS) -c src/os.c -o $@

$(BUILD)/os-sim-cli: src/cli.c $(BUILD)/os.o
	$(CC) $(CFLAGS) src/cli.c $(BUILD)/os.o -o $@

$(BUILD)/os-sim: src/gui.c src/gui.css.h $(BUILD)/os.o
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -Wno-deprecated-declarations src/gui.c $(BUILD)/os.o -o $@ $(GTK_LIBS)

# The stylesheet is compiled into the program so it runs from anywhere.
src/gui.css.h: src/gui.css
	{ echo 'static const char *APP_CSS ='; sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' -e 's/^/"/' -e 's/$$/\\n"/' src/gui.css; echo ';'; } > $@

# Milestone 1: real-time thread scheduling experiment (Linux only)
$(BUILD)/threads: threads/threads.c | $(BUILD)
	$(CC) $(CFLAGS) threads/threads.c -o $@ -pthread

$(BUILD)/test_os: tests/test_os.c $(BUILD)/os.o
	$(CC) $(CFLAGS) -Isrc tests/test_os.c $(BUILD)/os.o -o $@

test: $(BUILD)/test_os
	$(BUILD)/test_os

clean:
	rm -rf $(BUILD) src/gui.css.h

.PHONY: all cli test clean
