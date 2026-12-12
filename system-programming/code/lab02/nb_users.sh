#!/bin/bash
# nb_users.sh - Lab 2, part 6: error handling in a shell script.
# The file name is WRONG on purpose (/etc/password instead of /etc/passwd).
#
#   ./nb_users.sh                      error message shown on the terminal
#   ./nb_users.sh 2>/dev/null          error message thrown away
#   ./nb_users.sh 2>>errors.log        error message appended to a file
#   bash -x ./nb_users.sh              trace every command
#   bash -o pipefail ./nb_users.sh     the pipeline reports cat's failure

NB_USERS=$(cat /etc/password | wc -l)
echo "pipeline exit status: $?"

if [ "$NB_USERS" -gt 0 ]
then
    echo "$NB_USERS users are declared on your system"
else
    echo "an error must have occurred"
fi
