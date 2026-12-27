#!/bin/sh
# usage: short.sh FROM TO   lines of build/map/code.lst without the bytes of the code
sed -n "$1,$2p" "$(dirname "$0")/../../build/map/code.lst" | sed -E 's/^  ([0-9a-f]{4})  [0-9a-f]+ +/\1 /; s/  ; from / < /'
