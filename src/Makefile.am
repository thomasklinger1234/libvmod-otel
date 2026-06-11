AM_CFLAGS = $(VARNISHAPI_CFLAGS) -Wall -Werror
AM_LDFLAGS = $(VARNISHAPI_LIBS) $(VMOD_LDFLAGS)

vmod_LTLIBRARIES = libvmod_otel.la

libvmod_otel_la_LIBADD =
libvmod_otel_la_SOURCES = \
	vmod_otel.c

nodist_libvmod_otel_la_SOURCES = \
	vcc_otel_if.c \
	vcc_otel_if.h

dist_man_MANS = vmod_otel.3

@BUILD_VMOD_OTEL@

vmod_vcs_version.txt: $(nodist_libvmod_otel_la_SOURCES)

TESTS_ENVIRONMENT = \
	PATH="$(abs_builddir):$(VARNISH_TEST_PATH):$(PATH)" \
	LD_LIBRARY_PATH="$(VARNISH_LIBRARY_PATH)"
TEST_EXTENSIONS = .vtc
VTC_LOG_COMPILER = varnishtest -lv
AM_VTC_LOG_FLAGS = \
	-p vcl_path="$(abs_top_srcdir)/vcl:$(VARNISHAPI_VCLDIR)" \
	-p vmod_path="$(abs_builddir)/.libs:$(vmoddir):$(VARNISHAPI_VMODDIR)"

TESTS = \
	vtc/test_create_span_from_scratch.vtc \
  vtc/test_create_span_traceparent_received_valid.vtc \
  vtc/test_create_span_traceparent_received_invalid.vtc \
	vtc/test_create_span_bereq.vtc \
	vtc/test_create_span_happy.vtc

CLEANFILES = \
	$(builddir)/vcc_otel_if.c \
	$(builddir)/vcc_otel_if.h \
	$(builddir)/vmod_otel.rst \
	$(builddir)/vmod_otel.man.rst

DISTCLEANFILES = vmod_vcs_version.txt
