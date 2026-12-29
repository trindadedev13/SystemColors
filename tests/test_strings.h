/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef TEST_STRINGS_H
#define TEST_STRINGS_H

/* reads a strings.xml with one <string> per line; returns how many it found */
int test_strings_load(const char *xml_path);

#endif
