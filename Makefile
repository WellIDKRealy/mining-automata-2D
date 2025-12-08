CFLAGS := $(shell pkg-config --cflags --libs raylib) -lm -O0 -g

run: main
	./main

debug: main
	gdb ./main

main: main.c
	gcc main.c -o main ${CFLAGS}

clean:
	rm -f main

.PHONY: run debug clean
