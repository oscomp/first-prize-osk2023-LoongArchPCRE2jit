#!/bin/bash
cd pcre2
./autogen.sh
LD="loongarch64-unknown-linux-gnu-ld" CC="loongarch64-unknown-linux-gnu-gcc" ./configure --enable-debug --enable-jit -disable-shared --host="loongarch64-unknown-linux-gnu"  
make -j4
