# Makefile for g935rgb
# Standalone LED controller for Logitech G935/G933 headsets
#
# On OpenBSD, install dependencies first:
#   pkg_add hidapi
#
# Then build with:
#   make
#
# Install (optional):
#   make install

CC = cc
CFLAGS = -Wall -O2 -I/usr/local/include
LDFLAGS = -L/usr/local/lib -lhidapi-libusb
TARGET = g935rgb
PREFIX = /usr/local

# Source files
SRC = g935rgb.c
OBJ = $(SRC:.c=.o)

# Build target
all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ) $(LDFLAGS)
	@echo ""
	@echo "Build successful!"
	@echo "Run './$(TARGET)' to see usage information."
	@echo ""

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Install target
install: $(TARGET)
	install -m 755 $(TARGET) $(PREFIX)/bin/$(TARGET)
	@echo "Installed to $(PREFIX)/bin/$(TARGET)"

# Uninstall target
uninstall:
	rm -f $(PREFIX)/bin/$(TARGET)
	@echo "Removed $(PREFIX)/bin/$(TARGET)"

# Clean build artifacts
clean:
	rm -f $(OBJ) $(TARGET)

# Run with example (red logo)
test: $(TARGET)
	./$(TARGET) logo solid ff0000

.PHONY: all install uninstall clean test
