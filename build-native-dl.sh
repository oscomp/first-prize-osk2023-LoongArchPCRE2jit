#!/bin/sh
cd pcre2
./autogen.sh
./configure --enable-debug --enable-jit --with-link-size=3
make -j4
