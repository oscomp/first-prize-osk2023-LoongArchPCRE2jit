#!/bin/sh
cd pcre2
export CFLAGS="-mlsx"
./autogen.sh
./configure --enable-jit --enable-pcre2-16 --enable-pcre2-32 --disable-shared
make -j4
