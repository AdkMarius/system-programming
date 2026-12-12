CC      = gcc
CFLAGS  = -Wall -Wextra -g
PROGS   = sentence2words_fixed args getenv_demo print_environ system_status \
          popen_count env_lookup errno_demo

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

# Rebuild the fixed program with AddressSanitizer and feed it tricky input
check: sentence2words_fixed.c
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o s2w_asan sentence2words_fixed.c
	printf '  batman   is  really strong  \n' | ./s2w_asan
	printf '\n' | ./s2w_asan
	rm -f s2w_asan

clean:
	rm -f $(PROGS) s2w_asan *.o core core.* errors.log

.PHONY: all check clean
