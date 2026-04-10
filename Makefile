CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c11
LIBS    = -lcurl -lcjson
TARGET  = wfetch
SRC     = weatherfetch.c

PREFIX  = /usr/local
BINDIR  = $(PREFIX)/bin
MANDIR  = $(PREFIX)/share/man/man1

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET)      $(DESTDIR)$(BINDIR)/$(TARGET)
	install -Dm644 $(TARGET).1    $(DESTDIR)$(MANDIR)/$(TARGET).1
	gzip -f $(DESTDIR)$(MANDIR)/$(TARGET).1
	@echo "Installed. You may now check the weather from the terminal like a person of culture."

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	rm -f $(DESTDIR)$(MANDIR)/$(TARGET).1.gz
	@echo "Uninstalled. Much like myself from my previous place of employment."
