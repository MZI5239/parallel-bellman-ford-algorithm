
CC = gcc
CFLAGS = -O2 -Wall -pthread

all: par-naive par-optim seq par-csr-opt

par-naive:
		$(CC) -o par-naive par-naive.c $(CFLAGS)

par-optim:
		$(CC) -o par-optim par-optim.c $(CFLAGS)

seq:
		$(CC) -o seq seq.c $(CFLAGS)

par-csr-opt: par-csr-opt.c csr.o graphgen.o
		$(CC) -o par-csr-opt par-csr-opt.c csr.o graphgen.o $(CFLAGS)

csr.o: csr.c csr.h
		$(CC) -c csr.c $(CFLAGS)

graphgen.o: graphgen.c graphgen.h csr.h
		$(CC) -c graphgen.c $(CFLAGS)

debug:
		$(CC) -o par-naive par-naive.c -Wall -pthread -pg -g
		$(CC) -o par-optim par-optim.c -Wall -pthread -pg -g
		$(CC) -o seq seq.c -Wall -pthread -pg -g
		$(CC) -o par-csr-opt par-csr-opt.c csr.c graphgen.c -Wall -pthread -pg -g

clean:
		rm -f par-optim seq par-naive par-csr-opt csr.o graphgen.o
