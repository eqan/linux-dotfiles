CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11
PREFIX ?= $(HOME)/.local
GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0 gdk-pixbuf-2.0 sqlite3)
GTK_LIBS := $(shell pkg-config --libs gtk+-3.0 gdk-pixbuf-2.0 sqlite3)

all: clipboardd clipboard-show clipboard-menu clipboard-restore

clipboardd: clipboardd.c
	$(CC) $(CFLAGS) -o $@ $< -lX11 -lXfixes -lsqlite3

clipboard-show: clipboard-show.c
	$(CC) $(CFLAGS) -o $@ $<

clipboard-menu: clipboard-menu.c
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -o $@ $< $(GTK_LIBS)

clipboard-restore: clipboard-restore.c
	$(CC) $(CFLAGS) -o $@ $< -lsqlite3

install: clipboardd clipboard-show clipboard-menu clipboard-restore
	install -Dm755 clipboardd $(PREFIX)/bin/clipboardd
	install -Dm755 clipboard-show $(PREFIX)/bin/clipboard-show
	install -Dm755 clipboard-menu $(PREFIX)/bin/clipboard-menu
	install -Dm755 clipboard-restore $(PREFIX)/bin/clipboard-restore

clean:
	rm -f clipboardd clipboard-show clipboard-menu clipboard-restore
