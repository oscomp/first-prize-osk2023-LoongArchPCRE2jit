#!/bin/sh

gcc benchmark.c ../pcre2/.libs/libpcre2-8.a -I../pcre2/src -o bench
gcc benchmark-jit.c ../pcre2/.libs/libpcre2-8.a -I../pcre2/src -o bench-jit

echo "PCRE2:"
./bench input-text.txt
echo "PCRE2 with JIT:"
./bench-jit input-text.txt
