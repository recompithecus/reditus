// The companion port's wire format: see companion_proto.h.
#include "companion_proto.h"

#include <string.h>

typedef struct Cursor { const char *p, *end; } Cursor;

static void Ws(Cursor *c) {
  while (c->p < c->end && (*c->p == ' ' || *c->p == '\t' || *c->p == '\n' || *c->p == '\r'))
    c->p++;
}

static bool Eat(Cursor *c, char ch) {
  Ws(c);
  if (c->p < c->end && *c->p == ch) {
    c->p++;
    return true;
  }
  return false;
}

// A string without escapes (the protocol's strings need none): its start and length.
static bool Str(Cursor *c, const char **s, size_t *n) {
  if (!Eat(c, '"'))
    return false;
  *s = c->p;
  while (c->p < c->end && *c->p != '"') {
    if (*c->p == '\\')
      return false;
    c->p++;
  }
  if (c->p >= c->end)
    return false;
  *n = (size_t)(c->p - *s);
  c->p++;
  return true;
}

// A non-negative integer below 2^53.
static bool Num(Cursor *c, uint64_t *v) {
  Ws(c);
  uint64_t r = 0;
  const char *s = c->p;
  while (c->p < c->end && *c->p >= '0' && *c->p <= '9') {
    r = r * 10 + (uint64_t)(*c->p - '0');
    if (r >= (1ull << 53))
      return false;
    c->p++;
  }
  *v = r;
  return c->p > s;
}

// Skips one JSON value (for fields the protocol does not use).
static bool Skip(Cursor *c, int depth) {
  Ws(c);
  if (c->p >= c->end || depth > 16)
    return false;
  char ch = *c->p;
  if (ch == '"') {
    c->p++;
    while (c->p < c->end && *c->p != '"')
      c->p += (*c->p == '\\') ? 2 : 1;
    if (c->p >= c->end)
      return false;
    c->p++;
    return true;
  }
  if (ch == '{' || ch == '[') {
    char close = ch == '{' ? '}' : ']';
    c->p++;
    if (Eat(c, close))
      return true;
    do {
      if (ch == '{') {
        const char *k;
        size_t kn;
        if (!Str(c, &k, &kn) || !Eat(c, ':'))
          return false;
      }
      if (!Skip(c, depth + 1))
        return false;
    } while (Eat(c, ','));
    return Eat(c, close);
  }
  while (c->p < c->end && *c->p != ',' && *c->p != '}' && *c->p != ']')
    c->p++;
  return true;
}

static bool Ranges(Cursor *c, CompanionRequest *r, bool writes) {
  if (!Eat(c, '['))
    return false;
  if (Eat(c, ']'))
    return true;
  size_t total = 0;
  do {
    if (r->count >= kCompanionMaxRanges || !Eat(c, '['))
      return false;
    CompanionRange *g = &r->range[r->count++];
    uint64_t a, len;
    if (!Num(c, &a) || a > 0xffffff || !Eat(c, ','))
      return false;
    g->addr = (uint32_t)a;
    if (writes) {
      const char *s;
      size_t n;
      if (!Str(c, &s, &n))
        return false;
      int got = CompanionProto_Base64Decode(s, n, r->write_bytes + total, kCompanionMaxWrite - total);
      if (got <= 0)
        return false;
      g->data = r->write_bytes + total;
      g->len = (uint32_t)got;
      total += (size_t)got;
    } else {
      if (!Num(c, &len) || len == 0 || len > kCompanionMaxRead)
        return false;
      g->len = (uint32_t)len;
      total += len;
      if (total > kCompanionMaxRead)
        return false;
    }
    if (!Eat(c, ']'))
      return false;
  } while (Eat(c, ','));
  return Eat(c, ']');
}

static CompanionType TypeOf(const char *s, size_t n) {
  static const struct { const char *name; CompanionType t; } kTypes[] = {
    { "read", kCompanionType_Read }, { "state", kCompanionType_State },
    { "unlock_writes", kCompanionType_UnlockWrites }, { "write", kCompanionType_Write },
    { "subscribe", kCompanionType_Subscribe }, { "settings.list", kCompanionType_SettingsList },
    { "settings.get", kCompanionType_SettingsGet }, { "settings.set", kCompanionType_SettingsSet },
  };
  for (size_t i = 0; i < sizeof(kTypes) / sizeof(kTypes[0]); i++)
    if (strlen(kTypes[i].name) == n && memcmp(kTypes[i].name, s, n) == 0)
      return kTypes[i].t;
  return kCompanionType_Bad;
}

void CompanionProto_Parse(const char *json, size_t n, CompanionRequest *out) {
  memset(out, 0, sizeof(*out));
  Cursor c = { json, json + n };
  bool has_type = false, has_id = false, has_ranges = false, has_writes = false, has_value = false;
  const char *type = NULL;
  size_t type_n = 0;
  if (!Eat(&c, '{'))
    goto bad_json;
  if (!Eat(&c, '}')) {
    do {
      const char *k;
      size_t kn;
      if (!Str(&c, &k, &kn) || !Eat(&c, ':'))
        goto bad_json;
      if (kn == 4 && !memcmp(k, "type", 4)) {
        if (!Str(&c, &type, &type_n))
          goto bad_json;
        has_type = true;
      } else if (kn == 2 && !memcmp(k, "id", 2)) {
        if (!Num(&c, &out->id))
          goto bad_json;
        has_id = true;
      } else if (kn == 5 && !memcmp(k, "topic", 5)) {
        const char *ts;
        size_t tn;
        if (!Str(&c, &ts, &tn) || tn >= sizeof(out->topic))
          goto bad_json;
        memcpy(out->topic, ts, tn);
        out->topic[tn] = 0;
      } else if (kn == 3 && !memcmp(k, "key", 3)) {
        const char *ts;
        size_t tn;
        if (!Str(&c, &ts, &tn) || tn >= sizeof(out->key))
          goto bad_json;
        memcpy(out->key, ts, tn);
        out->key[tn] = 0;
      } else if (kn == 5 && !memcmp(k, "value", 5)) {
        // A string, a non-negative integer, true or false, kept as its text.
        Ws(&c);
        const char *ts = c.p;
        size_t tn;
        if (c.p < c.end && *c.p == '"') {
          if (!Str(&c, &ts, &tn))
            goto bad_json;
        } else {
          while (c.p < c.end && ((*c.p >= '0' && *c.p <= '9') || (*c.p >= 'a' && *c.p <= 'z')))
            c.p++;
          tn = (size_t)(c.p - ts);
          if (!tn)
            goto bad_json;
        }
        if (tn >= sizeof(out->value))
          goto bad_json;
        memcpy(out->value, ts, tn);
        out->value[tn] = 0;
        has_value = true;
      } else if (kn == 6 && !memcmp(k, "ranges", 6)) {
        if (has_writes || !Ranges(&c, out, false))
          goto bad_range;
        has_ranges = true;
      } else if (kn == 6 && !memcmp(k, "writes", 6)) {
        if (has_ranges || !Ranges(&c, out, true))
          goto bad_range;
        has_writes = true;
      } else if (!Skip(&c, 0)) {
        goto bad_json;
      }
    } while (Eat(&c, ','));
    if (!Eat(&c, '}'))
      goto bad_json;
  }
  Ws(&c);
  if (c.p != c.end || !has_type || !has_id)
    goto bad_json;
  out->type = TypeOf(type, type_n);
  if (out->type == kCompanionType_Bad) {
    out->error = "unknown_type";
    return;
  }
  if ((out->type == kCompanionType_Read && (!has_ranges || !out->count)) ||
      (out->type == kCompanionType_Write && (!has_writes || !out->count)) ||
      (out->type == kCompanionType_Subscribe && strcmp(out->topic, "collectibles") && strcmp(out->topic, "settings")) ||
      (out->type == kCompanionType_SettingsSet && (!out->key[0] || !has_value))) {
    out->type = kCompanionType_Bad;
    out->error = "bad_range";
  }
  return;
bad_range:
  out->type = kCompanionType_Bad;
  out->error = "bad_range";
  return;
bad_json:
  out->type = kCompanionType_Bad;
  out->error = "bad_json";
}

static const char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t CompanionProto_Base64Encode(const uint8_t *s, size_t n, char *d) {
  char *p = d;
  for (size_t i = 0; i < n; i += 3) {
    uint32_t v = (uint32_t)s[i] << 16 | (i + 1 < n ? (uint32_t)s[i + 1] << 8 : 0) | (i + 2 < n ? s[i + 2] : 0);
    *p++ = kB64[v >> 18 & 63];
    *p++ = kB64[v >> 12 & 63];
    *p++ = i + 1 < n ? kB64[v >> 6 & 63] : '=';
    *p++ = i + 2 < n ? kB64[v & 63] : '=';
  }
  *p = 0;
  return (size_t)(p - d);
}

static int B64Value(char ch) {
  const char *f = ch ? strchr(kB64, ch) : NULL;
  return f ? (int)(f - kB64) : -1;
}

int CompanionProto_Base64Decode(const char *s, size_t n, uint8_t *d, size_t cap) {
  if (n % 4)
    return -1;
  size_t out = 0;
  for (size_t i = 0; i < n; i += 4) {
    int v[4], pad = 0;
    for (int k = 0; k < 4; k++) {
      if (s[i + k] == '=' && i + 4 == n && k >= 2) {
        v[k] = 0;
        pad++;
      } else if ((v[k] = B64Value(s[i + k])) < 0 || pad) {
        return -1;
      }
    }
    uint32_t w = (uint32_t)v[0] << 18 | (uint32_t)v[1] << 12 | (uint32_t)v[2] << 6 | (uint32_t)v[3];
    uint8_t b[3] = { (uint8_t)(w >> 16), (uint8_t)(w >> 8), (uint8_t)w };
    for (int k = 0; k < 3 - pad; k++) {
      if (out >= cap)
        return -1;
      d[out++] = b[k];
    }
  }
  return (int)out;
}
