CC      = gcc
CFLAGS  = -Wall -Wextra -g -pthread
PROGS   = threads counter prodcons deadlock

all: $(PROGS)

%: %.c check.h
	$(CC) $(CFLAGS) -o $@ $<

# ThreadSanitizer: reports the data races at run time
tsan: counter.c prodcons.c check.h
	$(CC) $(CFLAGS) -fsanitize=thread -o counter_tsan counter.c
	$(CC) $(CFLAGS) -fsanitize=thread -o prodcons_tsan prodcons.c
	./prodcons_tsan cond 3 5 200
	./prodcons_tsan spin 3 5 200
	./counter_tsan mutex 4 1000
	-./counter_tsan none 4 1000

clean:
	rm -f $(PROGS) *_tsan *.o core core.*

.PHONY: all tsan clean
