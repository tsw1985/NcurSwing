# Template for a new application that uses the INSTALLED NcurSwing library
# ("sudo make install" or the .deb package). Copy this folder anywhere and rename APP.
#
#   make        builds ./$(APP)
#   make run    builds and runs it
#   make clean
#
# pkg-config gives the right -I/-L/-l flags, wherever the library was installed.
# If you installed it with "make PREFIX=$HOME/.local install", first run:
#   export PKG_CONFIG_PATH=$HOME/.local/lib/pkgconfig
#   export LD_LIBRARY_PATH=$HOME/.local/lib

APP     := my-app

CC      ?= cc
CFLAGS  ?= -O2 -g
override CFLAGS += -std=c11 -Wall -Wextra -Wno-unused-parameter $(shell pkg-config --cflags ncurswing)
LDLIBS  := $(shell pkg-config --libs ncurswing)
# For a binary that does not need libnswing.so on the target machine, use instead:
# LDLIBS := -Wl,-Bstatic -lnswing -Wl,-Bdynamic $(shell pkg-config --libs-only-l --static ncurswing | sed 's/-lnswing//')

SRC     := $(wildcard *.c)
OBJ     := $(SRC:%.c=build/%.o)

.PHONY: all run clean check-lib

all: check-lib $(APP)

check-lib:
	@pkg-config --exists ncurswing || { echo "NcurSwing is not installed (try: sudo make install in its folder)"; exit 1; }

$(APP): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJ) -o $@ $(LDLIBS)

build/%.o: %.c $(wildcard *.h) | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

run: all
	./$(APP)

clean:
	rm -rf build $(APP)
