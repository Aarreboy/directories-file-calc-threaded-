CC = gcc
CFLAGS = -g -std=gnu11 -Wall -Wextra -Wpedantic -Wmissing-declarations -Wmissing-prototypes -Wold-style-definition

mdu: mdu.o task_queue.o
	$(CC) $(CFLAGS) -o mdu mdu.o task_queue.o -pthread

mdu.o: mdu.c mdu.h task_queue.h
	$(CC) $(CFLAGS) -c mdu.c

task_queue.o: task_queue.c task_queue.h mdu.h
	$(CC) $(CFLAGS) -c task_queue.c

clean:
	rm -f mdu mdu.o task_queue.o
