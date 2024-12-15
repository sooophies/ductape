CC=cc
CFLAGS=-Wall -Wextra -Werror -pedantic
LIBS=

build: src/*.c
	$(CC) -o ctl $(CLFAGS) $(LIBS) $^

install: build
	cp ctl /usr/local/bin/
	cp src/libctl.h /usr/local/include/
	rm ./ctl

clean:
	rm ./ctl
