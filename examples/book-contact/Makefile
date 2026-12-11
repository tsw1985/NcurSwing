# Phone book (book-contact) - uses the NcurSwing library of this repository.
#   make          builds the library (if needed) and ./book-contact
#   make run      builds and runs it
#   make test     model + main window tests, without a terminal
#   make clean

NSWING  := ../..
LIB     := $(NSWING)/build/libnswing.a

CC      ?= cc
CFLAGS  ?= -O2 -g
override CFLAGS += -std=c11 -Wall -Wextra -Wno-unused-parameter -D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE \
                   -I$(NSWING)/include
LDLIBS  := $(LIB) $(shell pkg-config --libs ncursesw 2>/dev/null || echo -lncursesw) -lpthread -lm

SRC     := $(wildcard *.c)                  # main.c contact.c controller.c main_window.c ...
OBJ     := $(SRC:%.c=build/%.o)
APP_OBJ := $(filter-out build/main.o, $(OBJ))   # everything but main(): for the tests

.PHONY: all lib run test clean

all: book-contact

# the library is built by its own Makefile (it only recompiles what changed)
lib:
	$(MAKE) -C $(NSWING) lib

book-contact: $(OBJ) | lib
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJ) -o $@ $(LDLIBS)

build/%.o: %.c *.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

run: book-contact
	./book-contact

test: build/test_book | lib
	./build/test_book

build/test_book: tests/test_book.c $(APP_OBJ) | lib build
	$(CC) $(CFLAGS) -I. $(LDFLAGS) $< $(APP_OBJ) -o $@ $(LDLIBS)

clean:
	rm -rf build book-contact
