#ifndef SMW_INI_REWRITE_H_
#define SMW_INI_REWRITE_H_

// Sets keys in an ini text while keeping everything else byte for byte: comments, blank
// lines, other sections, the order of lines and the line ending style (CRLF or LF). Pure.
//
// Ini_Set: in [section] (names compared without case), the first line "key = value" (key
// without case, spaces around '=' allowed, not commented out) gets the new value with its
// "key = " part kept as written. Without such a line, "key = value" goes after the
// section's last non-blank line; without the section, the section and the key go at the
// end. Returns a new text (malloc), or NULL when out of memory.

#include <stddef.h>

char *Ini_Set(const char *text, const char *section, const char *key, const char *value);

#endif  // SMW_INI_REWRITE_H_
