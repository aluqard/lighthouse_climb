// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stddef.h>
#include "../include/app_store.h"

/* Bump when app_store_data_t changes and teach app_store_upgrade() the old one. */
enum { APP_STORE_VERSION = 4 };

/* Convert an older stored layout. False for an unknown one; out is then untouched. */
bool app_store_upgrade(uint16_t version, const void *old, size_t old_size, app_store_data_t *out);
