# `vmod_otel`

## DESCRIPTION

VMOD otel implements the [W3C Trace Context RFC](https://www.w3.org/TR/trace-context/) to add distributed tracing
capabilities to Varnish Cache at the request level.

When the Cache instance receives a request, it will perform the steps described
in [Processing Model](https://www.w3.org/TR/trace-context/#processing-model):

- If no `traceparent` header is received, a new one is created
- If a `traceparent` header is received, the header is parsed and validated
- If the validation fails, a fresh header is created
- Otherwise, a new span id is generated

The VTC test [test_create_span_happy.vtc](src/vtc/test_create_span_happy.vtc)
demonstrates the typical usage of the VMOD API.

Exporting OpenTelemetry data to remote systems is out of scope of this project and  should be offloaded to a sidecar running alongside the Cache instance
such as

- [varnishotelcollector](https://github.com/thomasklinger1234/varnishotelcollector)
- [varnish-otel](https://docs.varnish-software.com/varnish-otel/)
- [vcot](https://gitlab.com/uplex/varnish/VinylCacheOpenTelemetry)

## INSTALLATION

### Prerequisites

This VMOD supports both Varnish and Vinyl Cache 9.1.0 and higher.

- `libvarnishapi` or `libvinylapi` is auto-detected

All dependencies need to be detectable by `pkg-config`. For custom installations, refer to `./configure --help` and set
the appropriate environment variables.

### Building from source

This VMOD is using the standard build procedure:

- `./autogen.sh`
- `./configure`
- `make`
- `make check`
- `make coverage` (optional, requires ``lcov`` and ``genhtml`)
- `make install`

## SEE ALSO

- *vcl(3)*
- *varnishd(1)*
- *vinyld(1)*

## CONTRIBUTING

Refer to the [contribution guidelines](CONTRIBUTING.md).
