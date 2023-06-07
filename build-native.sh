#!/bin/sh
cd pcre2
./autogen.sh
./configure --enable-debug --enable-jit --disable-shared
make -j4
