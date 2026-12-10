AM_CFLAGS = \
	$(VCACHEAPI_CFLAGS) \
	-Wall \
	-Werror

AM_LDFLAGS = \
	$(VCACHEAPI_LIBS) \
	$(VMOD_LDFLAGS)

vmod_LTLIBRARIES = libvmod_otel.la

libvmod_otel_la_LIBADD =
libvmod_otel_la_SOURCES = \
	vmod_otel.c vmod_otel.h

nodist_libvmod_otel_la_SOURCES = \
	vcc_otel_if.c vcc_otel_if.h

dist_man_MANS = vmod_otel.3

@BUILD_VMOD_OTEL@

vmod_vcs_version.txt: $(nodist_libvmod_otel_la_SOURCES)

EXTRA_DIST = \
	vmod_vcs_version.txt \
	vmod_otel.man.rst

# Test suite

TESTS_ENVIRONMENT = \
	PATH="$(abs_builddir):$(VARNISH_TEST_PATH):$(PATH)" \
	LD_LIBRARY_PATH="$(VARNISH_LIBRARY_PATH)"
TEST_EXTENSIONS = .vtc
VTC_LOG_COMPILER = nice -n 19 vtest -E@VTESTEXT@ -l -v -b 1m
AM_VTC_LOG_FLAGS = \
	-p vcl_path="$(abs_top_srcdir)/vcl:$(VCACHEAPI_VCLDIR)" \
	-p vmod_path="$(abs_builddir)/.libs:$(vmoddir):$(VCACHEAPI_VMODDIR)"

TESTS = \
	vtc/test_create_span_from_scratch.vtc \
	vtc/test_create_span_traceparent_received_valid.vtc \
	vtc/test_create_span_traceparent_received_invalid.vtc \
	vtc/test_create_span_bereq.vtc \
	vtc/test_create_span_happy.vtc

EXTRA_DIST += $(TESTS)

# Coverage

gcov: clean
	$(AM_V_at)$(MAKE) $(AM_MAKEFLAGS) CC=gcc \
		CFLAGS="${AM_CFLAGS} --coverage -fno-inline -g -O0" check

coverage/lcov.info: gcov
if HAVE_LCOV
	$(AM_V_at)@mkdir $(builddir)/coverage
	$(AM_V_GEN) $(LCOV) $(QUIET) -c -d . -o  $(builddir)/coverage/lcov.info
else
	@echo "================================================="
	@echo "You need lcov installed to generate coverage data"
	@echo "================================================="
	@false
endif

coverage: coverage/lcov.info
if HAVE_GENHTML
	$(AM_V_GEN) $(GENHTML) $(QUIET) $(builddir)/coverage/lcov.info \
		-o  $(builddir)/coverage
else
	@echo "======================================================="
	@echo "You need genhtml installed to generate coverage reports"
	@echo "======================================================="
	@false
endif

CLEANFILES = \
	$(builddir)/vcc_otel_if.c \
	$(builddir)/vcc_otel_if.h \
	$(builddir)/vmod_otel.rst \
	$(builddir)/vmod_otel.man.rst

DISTCLEANFILES = vmod_vcs_version.txt

dist_doc_DATA = \
	vmod_otel.vcc \
	vmod_otel.man.rst

if HAVE_RST2MAN
dist_doc_MANS = \
	vmod_otel.3

.rst.1:
	$(AM_V_GEN) $(RST2MAN) $< $@
endif
