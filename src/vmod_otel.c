/* SPDX-License-Identifier: BSD-3-Clause */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

#include <cache/cache.h>
#include <cache/cache_filter.h>
#include <vcl.h>
#include <vrnd.h>
#include <vsb.h>
#include <vtim.h>

#include "vmod_otel.h"

#include "vcc_otel_if.h"

#define TRACE_CONTEXT_VERSION 0x00
#define TRACE_CONTEXT_VERSION_SIZE 2
#define TRACE_CONTEXT_FLAGS_SAMPLED 0x01
#define TRACE_CONTEXT_FLAGS_UNSAMPLED 0x00
#define TRACE_CONTEXT_FLAGS_SIZE 2
#define TRACE_CONTEXT_TRACE_ID_SIZE 32
#define TRACE_CONTEXT_PARENT_ID_SIZE 16

// pre-computed indices for parsing the traceparent
#define TRACE_PARENT_LENGTH 55
#define TRACE_PARENT_DELIM1_POS 2
#define TRACE_PARENT_DELIM2_POS                                               \
  TRACE_PARENT_DELIM1_POS + TRACE_CONTEXT_TRACE_ID_SIZE + 1
#define TRACE_PARENT_DELIM3_POS                                               \
  TRACE_PARENT_DELIM2_POS + TRACE_CONTEXT_PARENT_ID_SIZE + 1

#define OTEL_LOG(vsl, slt, fmt, __VARGS__)                                    \
  VSLb ((vsl), (slt), "OTEL:LOG: " fmt, __VARGS__)

static int
otel_check_lower_hex (const char *s, size_t len)
{
  for (size_t i = 0; i < len; i++)
    {
      char c = s[i];
      if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
        {
          return 0;
        }
    }

  return 1;
}

static int
otel_check_all_zero (const char *s, size_t len)
{
  for (size_t i = 0; i < len; i++)
    {
      if (s[i] != '0')
        return 1;
    }

  return 0;
}

struct otel_trace_context
{
  uint8_t tp_version;
  uint8_t tp_flags;
  uint8_t tp_trace_id[TRACE_CONTEXT_TRACE_ID_SIZE];
  uint8_t tp_parent_id[TRACE_CONTEXT_PARENT_ID_SIZE];
};

static int
otel_trace_context_parse (const char *tp, struct otel_trace_context *out)
{
  size_t tp_len;

  if (tp == NULL)
    return 0;

  tp_len = vstrlen (tp);

  // string length
  if (tp_len <= TRACE_PARENT_LENGTH && tp_len != TRACE_PARENT_LENGTH)
    return 0;

  // delimiters
  if (tp[TRACE_PARENT_DELIM1_POS] != '-' || tp[TRACE_PARENT_DELIM2_POS] != '-'
      || tp[TRACE_PARENT_DELIM3_POS] != '-')
    return 0;

  // version: 2 characters, no ff
  const char *tp_version = tp;
  if (!otel_check_lower_hex (tp_version, TRACE_CONTEXT_VERSION_SIZE))
    return 0;

  if (tp[0] == 'f' && tp[1] == 'f')
    return 0;

  if (tp[0] != '0' && tp[0] != '0')
    return 0;

  // trace-id: lower-hex, 32 characters, not all-zero
  const char *tp_trace_id = tp + TRACE_PARENT_DELIM1_POS + 1;
  if (!otel_check_lower_hex (tp_trace_id, TRACE_CONTEXT_TRACE_ID_SIZE))
    return 0;
  if (!otel_check_all_zero (tp_trace_id, TRACE_CONTEXT_TRACE_ID_SIZE))
    return 0;

  // parent-id, lower-hex, 16 characters, not all-zero
  const char *tp_parent_id = tp + TRACE_PARENT_DELIM2_POS + 1;
  if (!otel_check_lower_hex (tp_parent_id, TRACE_CONTEXT_PARENT_ID_SIZE))
    return 0;
  if (!otel_check_all_zero (tp_parent_id, TRACE_CONTEXT_PARENT_ID_SIZE))
    return 0;

  // flags: lower-hex, 00, 01
  const char *tp_flags = tp + TRACE_PARENT_DELIM3_POS + 1;
  if (!otel_check_lower_hex (tp_flags, TRACE_CONTEXT_FLAGS_SIZE))
    return 0;

  if (tp_flags[0] != '0'
      || tp_flags[1] > '1') /* validation should be on 8 bit, but in practice
                               only those values exists */
    return 0;

  out->tp_version = (uint8_t)strtol (tp_version, NULL, 16);
  memcpy (out->tp_trace_id, tp_trace_id, TRACE_CONTEXT_TRACE_ID_SIZE);
  memcpy (out->tp_parent_id, tp_parent_id, TRACE_CONTEXT_PARENT_ID_SIZE);
  out->tp_flags = (uint8_t)strtol (tp_flags, NULL, 16);

  return 1;
}

static void
otel_trace_context_init (struct otel_trace_context *otc)
{
  AN (otc);

  otc->tp_version = TRACE_CONTEXT_VERSION;
  otc->tp_flags = TRACE_CONTEXT_FLAGS_UNSAMPLED;

  memset (otc->tp_trace_id, '0', sizeof (otc->tp_trace_id));
  memset (otc->tp_parent_id, '0', sizeof (otc->tp_parent_id));
}

static void
otel_random_byte (unsigned char *out)
{
  AN (out);

  static char *alphabet = "abdcef0123456789";
  static size_t alphabet_size = 16;

  *out = alphabet[VRND_RandomTestable () % alphabet_size];
}

VCL_STRING
vmod_create_span (VRT_CTX, VCL_STRING traceparent)
{
  CHECK_OBJ_NOTNULL (ctx, VRT_CTX_MAGIC);

  struct vsb vsb[1];
  const char *res;
  int res_parse;

  struct otel_trace_context *otc
      = WS_Alloc (ctx->ws, sizeof (struct otel_trace_context));
  if (otc == NULL)
    {
      OTEL_LOG (ctx->vsl, SLT_VCL_Error, "%s: insufficient workspace",
                __func__);
      return (NULL);
    }

  if (traceparent == NULL || *traceparent == '\0')
    {
      traceparent = "";
    }

  otel_trace_context_init (otc);

  res_parse = otel_trace_context_parse (traceparent, otc);
  if (res_parse)
    {
      {
        for (int i = 0; i < TRACE_CONTEXT_PARENT_ID_SIZE; i++)
          {
            otel_random_byte (&otc->tp_parent_id[i]);
          }
      }
    }
  else
    {
      OTEL_LOG (ctx->vsl, SLT_Debug, "failed to parse traceparent (code %d)",
                res_parse);

      for (int i = 0; i < TRACE_CONTEXT_TRACE_ID_SIZE; i++)
        {
          otel_random_byte (&otc->tp_trace_id[i]);
        }

      for (int i = 0; i < TRACE_CONTEXT_PARENT_ID_SIZE; i++)
        {
          otel_random_byte (&otc->tp_parent_id[i]);
        }
    }

  WS_VSB_new (vsb, ctx->ws);
  VSB_printf (vsb, "%02x", otc->tp_version);
  VSB_cat (vsb, "-");
  for (int i = 0; i < TRACE_CONTEXT_TRACE_ID_SIZE; i++)
    {
      VSB_printf (vsb, "%c", otc->tp_trace_id[i]);
    }
  VSB_cat (vsb, "-");
  for (int i = 0; i < TRACE_CONTEXT_PARENT_ID_SIZE; i++)
    {
      VSB_printf (vsb, "%c", otc->tp_parent_id[i]);
    }
  VSB_cat (vsb, "-");
  VSB_printf (vsb, "%02x", otc->tp_flags);

  assert (VSB_len (vsb) == TRACE_PARENT_LENGTH);

  res = WS_VSB_finish (vsb, ctx->ws, NULL);
  if (res == NULL)
    {
      OTEL_LOG (ctx->vsl, SLT_Error, "insufficient workspace (%s)", __func__);
      return (NULL);
    }

  return (res);
}

/* for vrnd.h */
static pthread_mutex_t otel_vrnd_mtx;

static void
otel_vrnd_lock (void)
{
  PTOK (pthread_mutex_lock (&otel_vrnd_mtx));
}

static void
otel_vrnd_unlock (void)
{
  PTOK (pthread_mutex_unlock (&otel_vrnd_mtx));
}

int
vmod_event (VRT_CTX, struct vmod_priv *priv, enum vcl_event_e e)
{
  ASSERT_CLI ();
  CHECK_OBJ_NOTNULL (ctx, VRT_CTX_MAGIC);
  AN (priv);

  switch (e)
    {
    case VCL_EVENT_LOAD:
      PTOK (pthread_mutex_init (&otel_vrnd_mtx, NULL));
      VRND_Lock = otel_vrnd_lock;
      VRND_Unlock = otel_vrnd_unlock;
      VRND_SeedAll ();
      break;
    case VCL_EVENT_WARM:
      break;
    case VCL_EVENT_COLD:
      break;
    case VCL_EVENT_DISCARD:
      break;
    default:
      WRONG ("Unknown event type");
    }

  NEEDLESS (return (0));
}
