CXX = g++
CXXFLAGS = -std=c++17 -O2
TARGET = securepdf
SRC = main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

deps:
	@if command -v pacman >/dev/null 2>&1; then \
		sudo pacman -S --needed bubblewrap zathura zathura-pdf-poppler; \
	elif command -v apt >/dev/null 2>&1; then \
		sudo apt update && sudo apt install -y bubblewrap zathura; \
	elif command -v xbps-install >/dev/null 2>&1; then \
		sudo xbps-install -S bubblewrap zathura zathura-pdf-poppler; \
	else \
		echo "Cannot specify the package manager please install zathura and bubblewrap by hand."; \
		exit 1; \
	fi

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/$(TARGET)

clean:
	rm -f $(TARGET)
