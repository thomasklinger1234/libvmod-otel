#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

#include <cache/cache.h>
#include <cache/cache_filter.h>
#include <vcl.h>
#include <vsb.h>
#include <vtim.h>
#include <vrnd.h>

#include "vcc_otel_if.h"

#define TRACE_CONTEXT_VERSION 0x00
#define TRACE_CONTEXT_FLAGS_SAMPLED 0x01
#define TRACE_CONTEXT_FLAGS_UNSAMPLED 0x00
#define TRACE_CONTEXT_TRACE_ID_SIZE 32
#define TRACE_CONTEXT_PARENT_ID_SIZE 16
#define TRACE_CONTEXT_PARTS_SIZE 4

struct otel_trace_context {
    uint8_t tp_version;
    uint8_t tp_flags;
    unsigned char tp_trace_id[TRACE_CONTEXT_TRACE_ID_SIZE];
    unsigned char tp_parent_id[TRACE_CONTEXT_PARENT_ID_SIZE];
};

static int
otel_trace_context_validate_version(uint8_t v) {
    return (v == TRACE_CONTEXT_VERSION);
}

static int
otel_trace_context_validate_flags(uint8_t f) {
    return (f == TRACE_CONTEXT_FLAGS_SAMPLED || f == TRACE_CONTEXT_FLAGS_UNSAMPLED);
}

static int
otel_trace_context_validate_trace_id(const char *s) {
    size_t s_len = strlen(s);

    if (s_len != TRACE_CONTEXT_TRACE_ID_SIZE) {
        return (0);
    }

    for (int i = 0; i < s_len; i++) {
        if (s[i] != '0') {
            return (1);
        }
    }

    return (1);
}

static int
otel_trace_context_validate_parent_id(const char *s) {
    size_t s_len = strlen(s);

    if (s_len != TRACE_CONTEXT_PARENT_ID_SIZE) {
        return (0);
    }

    for (int i = 0; i < s_len; i++) {
        if (s[i] != '0') {
            return (1);
        }
    }

    return (1);
}

static void
otel_trace_context_init(struct otel_trace_context *otc) {
    AN(otc);

    otc->tp_version = TRACE_CONTEXT_VERSION;
    otc->tp_flags = TRACE_CONTEXT_FLAGS_SAMPLED;

    memset(otc->tp_trace_id, '0', sizeof(otc->tp_trace_id));
    memset(otc->tp_parent_id, '0', sizeof(otc->tp_parent_id));
}

static void
otel_random_byte(unsigned char *out) {
    AN(out);

    static char* alphabet = "abdcef0123456789";
    static size_t alphabet_size = 16;

    *out = alphabet[random() % alphabet_size];
}

VCL_STRING
vmod_create_span(VRT_CTX, VCL_STRING traceparent, VCL_BOOL sampled) {
    CHECK_OBJ_NOTNULL(ctx, VRT_CTX_MAGIC);

    struct vsb vsb[1];
    const char *res;

    struct otel_trace_context *otc = WS_Alloc(ctx->ws, sizeof(struct otel_trace_context));
    if (otc == NULL) {
        VSLb(ctx->vsl, SLT_VCL_Error,
		     "OTEL: insufficient workspace");
        return ("(insufficient workspace)");
    }

    otel_trace_context_init(otc);

    if (traceparent == NULL || *traceparent == '\0') {
        traceparent = "";
    }

    uint8_t tp_flags_in;
    uint8_t tp_version_in;
    char tp_trace_id_in[TRACE_CONTEXT_TRACE_ID_SIZE+1];
    char tp_parent_id_in[TRACE_CONTEXT_PARENT_ID_SIZE+1];

    int tp_parts_size = sscanf(traceparent, "%2hhx-%32[0-9a-f]-%16[0-9a-f]-%2hhx",
            &tp_version_in,
            tp_trace_id_in,
            tp_parent_id_in,
            &tp_flags_in);

    if (tp_parts_size == TRACE_CONTEXT_PARTS_SIZE &&
        otel_trace_context_validate_version(tp_version_in) &&
        otel_trace_context_validate_flags(tp_flags_in) &&
        otel_trace_context_validate_parent_id(tp_parent_id_in) &&
        otel_trace_context_validate_trace_id(tp_trace_id_in)
    ) {
        otc->tp_flags = tp_flags_in;
        otc->tp_version = tp_version_in;

        memcpy(otc->tp_trace_id, &tp_trace_id_in, TRACE_CONTEXT_TRACE_ID_SIZE);

        for (int i = 0; i < TRACE_CONTEXT_PARENT_ID_SIZE; i++) {
            otel_random_byte(&otc->tp_parent_id[i]);
        }
    } else {
        VSLb(ctx->vsl, SLT_Debug, "OTEL: failed to parse traceparent. only %d parts. creating new", tp_parts_size);

        for (int i = 0; i < TRACE_CONTEXT_TRACE_ID_SIZE; i++) {
            otel_random_byte(&otc->tp_trace_id[i]);
        }

        for (int i = 0; i < TRACE_CONTEXT_PARENT_ID_SIZE; i++) {
            otel_random_byte(&otc->tp_parent_id[i]);
        }

        if (sampled) {
            otc->tp_flags &= TRACE_CONTEXT_FLAGS_SAMPLED;
        } else {
            otc->tp_flags &= TRACE_CONTEXT_FLAGS_UNSAMPLED;
        }
    }

    WS_VSB_new(vsb, ctx->ws);
    VSB_printf(vsb, "%02x", otc->tp_version);
    VSB_cat(vsb, "-");
    for (int i = 0; i < TRACE_CONTEXT_TRACE_ID_SIZE; i++) {
        VSB_printf(vsb, "%c", otc->tp_trace_id[i]);
    }
    VSB_cat(vsb, "-");
    for (int i = 0; i < TRACE_CONTEXT_PARENT_ID_SIZE; i++) {
        VSB_printf(vsb, "%c", otc->tp_parent_id[i]);
    }
    VSB_cat(vsb, "-");
    VSB_printf(vsb, "%02x", otc->tp_flags);

    res = WS_VSB_finish(vsb, ctx->ws, NULL);
    if (res == NULL) {
        WS_MarkOverflow(ctx->ws);
        VSLb(ctx->vsl, SLT_Error, "OTEL: workspace overflow");
    }

    return (res);
}

int
vmod_event(VRT_CTX, struct vmod_priv *priv, enum vcl_event_e e) {
    ASSERT_CLI();
    CHECK_OBJ_NOTNULL(ctx, VRT_CTX_MAGIC);
    AN(priv);

    switch (e) {
        case VCL_EVENT_LOAD:
            VRND_SeedAll();
            break;
        case VCL_EVENT_WARM:
            break;
        case VCL_EVENT_COLD:
            break;
        case VCL_EVENT_DISCARD:
            break;
        default:
            WRONG("Unknown event type");
    }

    NEEDLESS(return(0));
}
