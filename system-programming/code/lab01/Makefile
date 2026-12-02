CC      = gcc
CFLAGS  = -Wall -Wextra -g
PROGS   = welcome sentence2words sentence2words_dynamic crash_demo segfault_demo

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Show every compilation stage of welcome.c, keeping the intermediate files
stages: welcome.c
	$(CC) -E welcome.c -o welcome.i
	$(CC) -S welcome.i -o welcome.s
	$(CC) -c welcome.s -o welcome.o
	$(CC) welcome.o -o welcome
	file welcome.i welcome.s welcome.o welcome

clean:
	rm -f $(PROGS) *.i *.s *.o core core.*

.PHONY: all stages clean
