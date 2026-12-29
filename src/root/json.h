/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef JSON_H
#define JSON_H

#include <stdbool.h>
#include <stddef.h>

/* Copies a JSON object to out with a member set to raw_value (already in JSON:
 * include the quotes of a string), replacing the old one. The other members are
 * kept as they are. Anything that is not an object counts as an empty one.
 * false if it does not fit. */
bool json_set(char *out, size_t cap, const char *object, const char *key,
              const char *raw_value);

#endif
