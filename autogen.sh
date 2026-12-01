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

VCACHEAPI_DATAROOTDIR=$(pkg-config --variable=datarootdir varnishapi 2>/dev/null || pkg-config --variable=datarootdir vinylapi 2>/dev/null)
export VCACHEAPI_DATAROOTDIR

mkdir -p m4
aclocal -I m4 -I "${VCACHEAPI_DATAROOTDIR}"
libtoolize --copy --force
autoheader
automake --add-missing --copy --foreign
autoconf
