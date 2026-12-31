CC      := gcc
TARGET  := bzputty
SRC     := bzputty.c
CFLAGS  := -O2 -Wall -Wextra -std=c11 -D_FORTIFY_SOURCE=2 -fstack-protector-strong -fPIE $(shell pkg-config --cflags gtk+-3.0)
LDFLAGS := -pie -Wl,-z,relro,-z,now $(shell pkg-config --libs gtk+-3.0) -lutil

.PHONY: all clean install

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET) $(HOME)/.local/bin/$(TARGET)
	@rm -f $(HOME)/.local/bin/bzputty_tabs   # remove pre-rename binary
