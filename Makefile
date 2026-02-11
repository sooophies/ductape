CC=cc
CFLAGS=-Wall -Wextra -Werror -pedantic
LIBS=
TARGET=ductape

build: src/main.c
	$(CC) -o $(TARGET) $(CFLAGS) $(LIBS) $^

install: build
	cp $(TARGET) /usr/local/bin/
	cp src/ductape.h /usr/local/include/
	rm ./$(TARGET)

clean:
	rm ./$(TARGET)
