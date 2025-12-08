CC=cc
CFLAGS=-Wall -Wextra -Werror -pedantic
LIBS=
TARGET=ctl

build: src/main.c
	$(CC) -o $(TARGET) $(CFLAGS) $(LIBS) $^

install: build
	cp $(TARGET) /usr/local/bin/
	mkdir -p /usr/local/include/so
	cp src/ctl.h /usr/local/include/so/
	rm ./$(TARGET)

clean:
	rm ./$(TARGET)
