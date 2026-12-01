#!/bin/sh

set -e
set -u

if ! command -v libtoolize >/dev/null; then
    echo "libtoolize: command not found, falling back to glibtoolize" >&2
    alias libtoolize=glibtoolize
fi

if [ -d ".git" ]; then
    git submodule init
    git submodule update --init --recursive
fi

VARNISHAPI_DATAROOTDIR=$(pkg-config --variable=datarootdir varnishapi 2>/dev/null)
export VARNISHAPI_DATAROOTDIR

mkdir -p m4
autoreconf -fi
