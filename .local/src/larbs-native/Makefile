CXX ?= c++
PREFIX ?= $(HOME)/.local
PKG_CONFIG ?= pkg-config

COMMON_FLAGS := -std=c++20 -O2 -pipe -Wall -Wextra -Wpedantic
SQLITE_FLAGS := $(shell $(PKG_CONFIG) --cflags --libs sqlite3)
UTF8PROC_FLAGS := $(shell $(PKG_CONFIG) --cflags --libs libutf8proc)
GMIME_FLAGS := $(shell $(PKG_CONFIG) --cflags --libs gmime-3.0)

PROGRAMS := clipboard-images neomutt-address-query mail-address-index

.PHONY: all install clean

all: $(PROGRAMS)

clipboard-images: clipboard_images.cpp
	$(CXX) $(COMMON_FLAGS) $< $(SQLITE_FLAGS) -o $@

neomutt-address-query: neomutt_address_query.cpp
	$(CXX) $(COMMON_FLAGS) $< $(UTF8PROC_FLAGS) $(SQLITE_FLAGS) -o $@

mail-address-index: mail_address_index.cpp
	$(CXX) $(COMMON_FLAGS) $< $(GMIME_FLAGS) $(UTF8PROC_FLAGS) $(SQLITE_FLAGS) -o $@

install: all
	install -Dm755 clipboard-images "$(DESTDIR)$(PREFIX)/bin/clipboard-images"
	install -Dm755 neomutt-address-query "$(DESTDIR)$(PREFIX)/bin/neomutt-address-query"
	install -Dm755 mail-address-index "$(DESTDIR)$(PREFIX)/bin/mail-address-index"

clean:
	rm -f $(PROGRAMS)
