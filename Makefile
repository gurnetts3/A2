CC = gcc
CFLAGS = -Wall -std=c99

main: main.o packInv.o readInv.o
	$(CC) $(CFLAGS) -g -o main main.o packInv.o readInv.o


main.o: main.c sharedInv.h
	$(CC) $(CFLAGS) -c main.c

packInv.o: packInv.c packInv.h sharedInv.h
	$(CC) $(CFLAGS) -c packInv.c

readInv.o: readInv.c readInv.h sharedInv.h
	$(CC) $(CFLAGS) -c readInv.c

.PHONY: clean

clean:
	rm -f *.o main a.out *.bin