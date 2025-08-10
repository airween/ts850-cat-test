FLAGS=`pkg-config --cflags --libs hamlib`

all:
	gcc -Wall -O0 -g main.c -o rigtest -pthread -I/usr/local/include -I/usr/include/libusb-1.0 -L/usr/local/lib -lhamlib

clean:
	rm -f rigtest *.o
