#!/bin/sh

set -e
set -u

WORK_DIR=$(pwd)
ROOT_DIR=$(dirname "$0")

cd "$ROOT_DIR"

if ! command -v libtoolize >/dev/null; then
    echo "libtoolize: command not found, falling back to glibtoolize" >&2
    alias libtoolize=glibtoolize
fi

pkg-config --exists --print-errors varnishapi

VARNISHAPI_DATAROOTDIR=$(pkg-config --variable=datarootdir varnishapi)
export VARNISHAPI_DATAROOTDIR

mkdir -p m4
autoreconf -i "$ROOT_DIR"

cd "$WORK_DIR"
"$ROOT_DIR"/configure "$@"
