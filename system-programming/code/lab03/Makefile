CC      = gcc
CFLAGS  = -Wall -Wextra -g
PROGS   = stat_info access_check new_user_xml file_ops mycp lseek_demo unlink_open

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS) *.o core core.* *.xml *.dat ghost.txt
	rm -rf sandbox

.PHONY: all clean
