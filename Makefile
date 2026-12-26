CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
LDFLAGS  ?=
LDLIBS   ?= -lseccomp

PREFIX   ?= /usr/local
TARGET    = securepdf
SRC       = main.cpp

.PHONY: all deps install uninstall clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

deps:
	@if command -v pacman >/dev/null 2>&1; then \
		sudo pacman -S --needed bubblewrap zathura zathura-pdf-poppler libseccomp xorg-server-xephyr; \
	elif command -v apt >/dev/null 2>&1; then \
		sudo apt update && sudo apt install -y bubblewrap zathura libseccomp-dev xserver-xephyr; \
	elif command -v xbps-install >/dev/null 2>&1; then \
		sudo xbps-install -S bubblewrap zathura zathura-pdf-poppler libseccomp-devel xorg-server-xephyr; \
	else \
		echo "Cannot detect package manager; please install bubblewrap, zathura, libseccomp, and Xephyr manually."; \
		exit 1; \
	fi

install: $(TARGET)
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -m 755 "$(TARGET)" "$(DESTDIR)$(PREFIX)/bin/$(TARGET)"

uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/$(TARGET)"

clean:
	rm -f $(TARGET)
