#!/bin/sh
# filetype.sh - Lab 2, part 4: say whether the argument is a directory or a regular file.
# Usage: ./filetype.sh PATH
# Exit status: 0 = directory or file, 1 = other type / doesn't exist, 2 = wrong usage.

if [ $# -ne 1 ]; then
    echo "Usage: $0 PATH" >&2          # errors go to stderr (channel 2)
    exit 2
fi

if [ -d "$1" ]; then                  # always quote "$1": names can contain spaces
    echo "$1 : is a directory"
elif [ -f "$1" ]; then
    echo "$1 : is a file"
else
    echo "$1 : does not exist or is another type (device, socket...)" >&2
    exit 1
fi
