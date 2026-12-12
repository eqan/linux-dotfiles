#!/bin/sh

multiple=$1
directory=$2
save=$3
path=$4
selection=$5
debug=$6

shift 6
set -e

if [ "$debug" = 1 ]; then
	set -x
fi

lf_command="$HOME/.local/bin/lfub"
if [ "$save" = 1 ]; then
	set -- "$@" "$lf_command" -selection-path "$selection" "$path"
elif [ "$directory" = 1 ]; then
	set -- "$@" "$lf_command" -last-dir-path "$selection" "$path"
else
	set -- "$@" "$lf_command" -selection-path "$selection" "$path"
fi

"$@"
