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

testRead: testing/test_read.c readInv.o readInv.h sharedInv.h
	$(CC) $(CFLAGS) -I. -o testRead testing/test_read.c readInv.o

test: testRead packInvTest1 packInvTest2 packInvTest3 packInvTest4 packInvTest5 packInvTest6 packInvTest7 packInvTest8 packInvTest9 
	./testRead

.PHONY: clean test packInvTest1 packInvTest2 packInvTest3 packInvTest4 packInvTest5 packInvTest6 packInvTest7 packInvTest8 packInvTest9

clean:
	rm -f *.o main a.out *.bin testRead test.bin *TEST.txt

packInvTest1: testing/packInvTest1.log testing/packInvTest1Correct.txt
	-./main -i testing/packInvTest1.log -o packInvTest1.bin > packInvTest1TEST.txt

packInvTest1Diff: packInvTest1TEST.txt testing/packInvTest1Correct.txt
	diff packInvTest1TEST.txt testing/packInvTest1Correct.txt

packInvTest2: testing/packInvTest2.log testing/packInvTest2Correct.txt
	./main -i testing/packInvTest2.log -o packInvTest2.bin
	./main -i testing/packInvTest2.log -o packInvTest2.bin > packInvTest2TEST.txt
	diff packInvTest2TEST.txt testing/packInvTest2Correct.txt

packInvTest3: testing/packInvTest3.log  testing/packInvTest3Correct.txt
	./main -i testing/packInvTest3.log -o packInvTest3.bin
	./main -i testing/packInvTest3.log -o packInvTest3.bin > packInvTest3TEST.txt
	diff packInvTest3TEST.txt testing/packInvTest3Correct.txt	

packInvTest4: testing/packInvTest4.log  testing/packInvTest4Correct.txt
	./main -i testing/packInvTest4.log -o packInvTest4.bin
	./main -i testing/packInvTest4.log -o packInvTest4.bin > packInvTest4TEST.txt
	diff packInvTest4TEST.txt testing/packInvTest4Correct.txt	

packInvTest5: testing/packInvTest5.log  testing/packInvTest5Correct.txt
	./main -i testing/packInvTest5.log -o packInvTest5.bin
	./main -i testing/packInvTest5.log -o packInvTest5.bin > packInvTest5TEST.txt
	diff packInvTest5TEST.txt testing/packInvTest5Correct.txt

packInvTest6: testing/packInvTest6.log testing/packInvTest6Correct.txt
	./main -i testing/packInvTest6.log -o packInvTest6.bin
	./main -i testing/packInvTest6.log -o packInvTest6.bin > packInvTest6TEST.txt
	diff packInvTest6TEST.txt testing/packInvTest6Correct.txt

packInvTest7: testing/packInvTest7.log testing/packInvTest7Correct.txt
	./main -i testing/packInvTest7.log -o packInvTest7.bin -s 
	./main -i testing/packInvTest7.log -o packInvTest7.bin -s > packInvTest7TEST.txt
	diff packInvTest7TEST.txt testing/packInvTest7Correct.txt

packInvTest8: testing/packInvTest8.log testing/packInvTest8Correct.txt
	./main -i testing/packInvTest8.log -o packInvTest8.bin -c
	./main -i testing/packInvTest8.log -o packInvTest8.bin -c > packInvTest8TEST.txt
	diff packInvTest8TEST.txt testing/packInvTest8Correct.txt


packInvTest9: testing/logSample.log testing/packInvTest9Correct.txt
	./main -i testing/logSample.log -o packInvTest9.bin -c -s
	./main -i testing/logSample.log -o packInvTest9.bin -c -s > packInvTest9TEST.txt
	diff packInvTest9TEST.txt testing/packInvTest9Correct.txt

packInvTestPRE: testing/packInvTest7.log
	./main -i testing/packInvTest7.log -o packInvTest7.bin -c
	./main -i testing/packInvTest7.log -o packInvTest7.bin -c > testing/packInvTest7Correct.txt

packInvTestPRE9: testing/logSample.log
	./main -i testing/logSample.log -o packInvTest9.bin -c -s
	./main -i testing/logSample.log -o packInvTest9.bin -c -s> testing/packInvTest9Correct.txt


