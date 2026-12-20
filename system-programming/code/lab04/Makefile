CC      = gcc
CFLAGS  = -Wall -Wextra -g
PROGS   = fork_basics run_cmd zombie_orphan parent_child shared_file pipe_demo

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS) *.o core core.* shared.txt

.PHONY: all clean
