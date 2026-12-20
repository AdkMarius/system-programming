#!/bin/bash
# users.sh: list the accounts of /etc/passwd (Lab 4 part 1)
#   ./users.sh        every account
#   ./users.sh -h     human accounts only (UID 1000-59999)
if [ "$1" = "-h" ]; then
    awk -F: '$3 >= 1000 && $3 < 60000 { print $1 }' /etc/passwd
else
    cut -d: -f1 /etc/passwd
fi
