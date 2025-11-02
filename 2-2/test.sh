#!/usr/bin/bash

for i in {1..100}
do
    echo "$i"
    ./client -h 0.0.0.0 -p 9999 -d &
done

