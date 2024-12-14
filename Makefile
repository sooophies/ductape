CC=cc
CFLAGS=-Wall -Wextra -Werror -pedantic
LIBS=

build: src/*.c
	$(CC) -o ctl $(CLFAGS) $(LIBS) $^

install: build
	cp ctl /usr/local/bin/
	rm ./ctl

clean:
	rm ./ctl
