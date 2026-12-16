// Sets keys in an ini text, keeping the rest as written: see ini_rewrite.h.
#include "ini_rewrite.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Line { const char *p; size_t n; } Line;  // without its line ending

static bool EqNoCase(const char *a, size_t an, const char *b) {
  size_t bn = strlen(b);
  if (an != bn)
    return false;
  for (size_t i = 0; i < an; i++)
    if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
      return false;
  return true;
}

static const char *SkipWs(const char *p, const char *end) {
  while (p < end && (*p == ' ' || *p == '\t'))
    p++;
  return p;
}

// "[name]" (spaces allowed around): the name, or NULL.
static const char *SectionName(Line l, size_t *n) {
  const char *p = SkipWs(l.p, l.p + l.n), *end = l.p + l.n;
  while (end > p && (end[-1] == ' ' || end[-1] == '\t'))
    end--;
  if (p >= end || *p != '[' || end[-1] != ']')
    return NULL;
  *n = (size_t)(end - p - 2);
  return p + 1;
}

// "key = ..." with this key: where its value starts (after "= " as written), or NULL.
static const char *KeyValue(Line l, const char *key) {
  const char *p = SkipWs(l.p, l.p + l.n), *end = l.p + l.n;
  const char *k = p;
  while (p < end && *p != '=' && *p != ' ' && *p != '\t')
    p++;
  if (!EqNoCase(k, (size_t)(p - k), key))
    return NULL;
  p = SkipWs(p, end);
  if (p >= end || *p != '=')
    return NULL;
  return SkipWs(p + 1, end);
}

typedef struct Buf { char *p; size_t n, cap; bool bad; } Buf;

static void Add(Buf *b, const char *s, size_t n) {
  if (b->bad)
    return;
  if (b->n + n + 1 > b->cap) {
    size_t cap = (b->n + n + 1) * 2;
    char *q = realloc(b->p, cap);
    if (!q) {
      b->bad = true;
      return;
    }
    b->p = q, b->cap = cap;
  }
  memcpy(b->p + b->n, s, n);
  b->n += n;
  b->p[b->n] = 0;
}

static void AddStr(Buf *b, const char *s) { Add(b, s, strlen(s)); }

char *Ini_Set(const char *text, const char *section, const char *key, const char *value) {
  const char *nl = strstr(text, "\r\n") ? "\r\n" : "\n";
  size_t len = strlen(text);
  // Split into lines; remember the ending of each.
  size_t cap = 16, count = 0;
  Line *lines = malloc(cap * sizeof(Line));
  if (!lines)
    return NULL;
  for (const char *p = text; p < text + len;) {
    const char *e = memchr(p, '\n', (size_t)(text + len - p));
    size_t n = e ? (size_t)(e - p) : (size_t)(text + len - p);
    if (count == cap) {
      Line *q = realloc(lines, (cap *= 2) * sizeof(Line));
      if (!q) {
        free(lines);
        return NULL;
      }
      lines = q;
    }
    lines[count++] = (Line){ p, n && p[n - 1] == '\r' ? n - 1 : n };
    p = e ? e + 1 : text + len;
  }
  // Find the section, its last non-blank line and the key's line.
  long sec = -1, last = -1, hit = -1;
  const char *val = NULL;
  for (size_t i = 0; i < count; i++) {
    size_t sn;
    const char *s = SectionName(lines[i], &sn);
    if (s) {
      if (sec >= 0)
        break;
      if (EqNoCase(s, sn, section))
        sec = last = (long)i;
      continue;
    }
    if (sec < 0)
      continue;
    if (SkipWs(lines[i].p, lines[i].p + lines[i].n) < lines[i].p + lines[i].n)
      last = (long)i;
    const char *v = KeyValue(lines[i], key);
    if (v && hit < 0)
      hit = (long)i, val = v;
  }
  Buf b = { 0 };
  for (size_t i = 0; i < count; i++) {
    const char *end_of_line = lines[i].p + lines[i].n;
    const char *raw_end = i + 1 < count ? lines[i + 1].p : text + len;
    if ((long)i == hit) {
      Add(&b, lines[i].p, (size_t)(val - lines[i].p));
      AddStr(&b, value);
      Add(&b, end_of_line, (size_t)(raw_end - end_of_line));
      continue;
    }
    Add(&b, lines[i].p, (size_t)(raw_end - lines[i].p));
    if ((long)i == last && hit < 0) {
      if (raw_end == end_of_line)
        AddStr(&b, nl);  // the section ended the file without a line ending
      AddStr(&b, key), AddStr(&b, " = "), AddStr(&b, value), AddStr(&b, nl);
    }
  }
  if (sec < 0) {
    if (b.n && b.p[b.n - 1] != '\n')
      AddStr(&b, nl);
    if (b.n)
      AddStr(&b, nl);
    AddStr(&b, "["), AddStr(&b, section), AddStr(&b, "]"), AddStr(&b, nl);
    AddStr(&b, key), AddStr(&b, " = "), AddStr(&b, value), AddStr(&b, nl);
  }
  free(lines);
  if (b.bad || !b.p) {
    free(b.p);
    return b.bad ? NULL : strdup("");
  }
  return b.p;
}
