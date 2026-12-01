#!/bin/sh
# build.sh CC SOURCES DESTINATION: the samples, static except hello_dynamic.
set -eu
cc=$1 sources=$2 destination=$3
for source in "$sources"/*.c; do
    name=$(basename "$source" .c)
    $cc -Os -static -o "$destination/$name" "$source"
done
$cc -Os -o "$destination/hello_dynamic" "$sources/hello.c"
i686-linux-gnu-strip "$destination"/*
cp "$sources"/*.c "$sources"/notes.txt "$destination/"
