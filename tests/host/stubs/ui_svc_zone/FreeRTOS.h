// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Host stand-in for FreeRTOS.h, for uiSvcZoneTest only: the heap core/ui/ui_svc_zone.c takes a record's buffer from
#ifndef UI_SVC_ZONE_STUB_FREERTOS_H
#define UI_SVC_ZONE_STUB_FREERTOS_H

#include <stdlib.h>

#define pvPortMalloc(n)	malloc(n)
#define vPortFree(p)	free(p)

#endif
