// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdio.h>

static int s_checks;
static int s_failures;

#define CHECK(expression) do { \
        ++s_checks; \
        if (!(expression)) { \
            ++s_failures; \
            printf("%s:%d: %s: failed: %s\n", __FILE__, __LINE__, __func__, #expression); \
        } \
    } while (0)

static inline int check_report(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, s_checks, s_failures);
    return s_failures ? 1 : 0;
}
