# BASEBALL 9 - Linux Edition
# Personal educational fan port. Original game/assets (c) Playus Soft. Code MIT.

CXX         ?= g++
SDL2_CONFIG ?= sdl2-config
CXXFLAGS    ?= -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter
CXXFLAGS    += $(shell $(SDL2_CONFIG) --cflags)
LDFLAGS     ?=
LDFLAGS     += $(shell $(SDL2_CONFIG) --libs) -lm

PREFIX ?= /usr/local
DESTDIR ?=

BIN := build/baseball9
SRC := src/main.cpp
HDR := src/common.h src/game.h src/play.h

.PHONY: all clean run selftest appimage dist install uninstall

all: $(BIN)

$(BIN): $(SRC) $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN) $(LDFLAGS)

run: $(BIN)
	./$(BIN)

selftest: $(BIN)
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./$(BIN) --selftest

appimage: $(BIN)
	./scripts/package-linux.sh

dist: appimage

install: $(BIN)
	install -Dm755 $(BIN) $(DESTDIR)$(PREFIX)/bin/baseball9
	mkdir -p $(DESTDIR)$(PREFIX)/share/baseball9
	cp -r assets $(DESTDIR)$(PREFIX)/share/baseball9/

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/baseball9
	rm -rf $(DESTDIR)$(PREFIX)/share/baseball9

clean:
	rm -rf build dist AppDir
