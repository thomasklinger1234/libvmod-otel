AC_PREREQ([2.68])
AC_INIT([libvmod-otel], [trunk], [], [vmod-otel])
AC_COPYRIGHT([Copyright 2026 Thomas Klinger])
AC_CONFIG_MACRO_DIR([m4])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_HEADERS([config.h])

AM_INIT_AUTOMAKE([1.12 -Wall -Werror foreign parallel-tests])
AM_SILENT_RULES([yes])

AM_PROG_AR

AC_PROG_CC
AC_PROG_CXX
AC_CANONICAL_HOST

AC_ARG_VAR([RST2MAN], [the program to build manuals from reStructuredText])
AC_CHECK_PROGS(RST2MAN, [rst2man rst2man.py])
AM_CONDITIONAL(HAVE_RST2MAN, [test -n "$RST2MAN"])

AC_ARG_VAR([LCOV], [])
AC_CHECK_PROGS([LCOV], [lcov])
AM_CONDITIONAL(HAVE_LCOV, [test -n "$LCOV"])

AC_ARG_VAR([GENHTML], [])
AC_CHECK_PROGS([GENHTML], [genhtml])
AM_CONDITIONAL(HAVE_GENHTML, [test -n "$GENHTML"])

VCACHE_REQUIRE(
    [[varnish], [9.1.0]],
    [[vinyl], [9.1.0]]
)
VCACHE_VMODS([otel])
VCACHE_COUNTERS([])

# MacOS workaround. Brew packaging should produce .so and .dylib
case "${host_os}" in
    darwin*)
        VTESTEXT="${VTESTEXT%.so}.dylib"
        AC_SUBST([VTESTEXT])
        ;;
esac

LT_PREREQ([2.2.6])
LT_INIT([dlopen disable-static])

PKG_PROG_PKG_CONFIG

AC_CONFIG_FILES([
    Makefile
    src/Makefile
])

AC_OUTPUT

AS_ECHO("
    ==== $PACKAGE_STRING ====

    vcache:       ${vcacheapi} $VCACHE_VERSION
    prefix:       $prefix
    vmoddir:      $vmoddir
    vcldir:       $vcldir
    pkgvcldir:    $pkgvcldir

    compiler:     $CC
    cflags:       $CFLAGS
    ldflags:      $LDFLAGS
")
