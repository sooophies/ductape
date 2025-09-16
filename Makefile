CC=cc
CFLAGS=-Wall -Wextra -Werror -pedantic
LIBS=

build: src/*.c
	$(CC) -o ctl $(CLFAGS) $(LIBS) $^

install: build
	cp ctl /usr/local/bin/
	mkdir -p /usr/local/include/so
	cp src/ctl.h /usr/local/include/so/
	rm ./ctl

clean:
	rm ./ctl
