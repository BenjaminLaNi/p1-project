//
// Created by Benjamin on 03/12/2026.
//

#ifndef P1_PROJECT_TRACY_H
#define P1_PROJECT_TRACY_H

#ifdef TRACY_ENABLE
#include <tracy/TracyC.h>
#else
#define TracyCZoneN(ctx, name, active)
#define TracyCZoneEnd(ctx)
#define TracyCFrameMark
#define TracyCPlotI(name, val)
#define TracyCAlloc(ptr, size)
#define TracyCFree(ptr)
#endif

#endif //P1_PROJECT_TRACY_H
