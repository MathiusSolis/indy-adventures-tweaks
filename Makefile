# IndyAdventuresTweaks: build with the i686 MinGW-w64 toolchain (Arch/CachyOS: pacman -S mingw-w64-gcc)
CC      = i686-w64-mingw32-gcc
CFLAGS  = -O2 -Wall -Wextra
LDFLAGS = -shared -s -static-libgcc
LIBS    = -lwinmm
VERSION = 0.1

all: IndyAdventuresTweaks.asi

IndyAdventuresTweaks.asi: src/indyadventurestweaks.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LIBS)

dist: IndyAdventuresTweaks.asi
	@mkdir -p dist
	python3 -c "import zipfile; z=zipfile.ZipFile('dist/IndyAdventuresTweaks-$(VERSION).zip','w',zipfile.ZIP_DEFLATED); [z.write(f) for f in ('IndyAdventuresTweaks.asi','IndyAdventuresTweaks.ini','README.md','README.es.md','LICENSE')]; z.close()"

clean:
	rm -rf IndyAdventuresTweaks.asi dist

.PHONY: all dist clean
