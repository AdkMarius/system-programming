#!/bin/bash
# trap_demo.sh: intercept signals in a script, clean up on exit
tmp=$(mktemp)
trap 'rm -f "$tmp"; echo "cleanup done"' EXIT       # whatever the reason for leaving
trap 'echo "SIGINT caught, I keep going"' INT
trap 'echo "SIGTERM caught, leaving"; exit 143' TERM

echo "PID $$, try: kill -INT $$ ; kill -TERM $$"
while true; do
    sleep 1 &
    wait $!                     # wait is interrupted at once by a trapped signal
done
