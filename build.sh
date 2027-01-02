#!/bin/sh
set -eu
cd "$(dirname "$0")"
make -C src/common -j4 bin CELLVIC=1 CFLAGS_NATIVE=-O1
make -C src/cloudpilot -j4 bin CELLVIC=1 CFLAGS_NATIVE=-O1 LDFLAGS_NATIVE="-pthread -ldl -lz"
