CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address -fno-omit-frame-pointer
LIBS = upper_lib/libtransform.so lower_lib/libtransform.so swap_lib/libtransform.so

.PHONY: all clean test

all: strtransform $(LIBS)

libcharutil.o: libcharutil.c libcharutil.h
	$(CC) $(CFLAGS) -fPIC -c $< -o $@

libcharutil.a: libcharutil.o
	ar rcs $@ $<

upper_lib/libtransform.so: upper_lib/transformLine_lib.c libcharutil.a
	$(CC) $(CFLAGS) -fPIC -shared $< -L. -lcharutil -o $@

lower_lib/libtransform.so: lower_lib/transformLine_lib.c libcharutil.a
	$(CC) $(CFLAGS) -fPIC -shared $< -L. -lcharutil -o $@

swap_lib/libtransform.so: swap_lib/transformLine_lib.c libcharutil.a
	$(CC) $(CFLAGS) -fPIC -shared $< -L. -lcharutil -o $@

strtransform: strtransform.c upper_lib/libtransform.so
	$(CC) $(CFLAGS) $< -Lupper_lib -ltransform -o $@

test: all
	./test.sh

clean:
	rm -f strtransform libcharutil.o libcharutil.a $(LIBS)
