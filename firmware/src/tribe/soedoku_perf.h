/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SOEDOKU_PERF_H
#define SOEDOKU_PERF_H
#include <stdint.h>
static inline uint32_t soedoku_profile_pack(const uint32_t t[3], uint32_t budget)
{
    uint32_t out = 0;
    if (!budget) return 0;
    for (unsigned i=0;i<3;i++) {
        uint32_t unit = budget / 100u;
        if (!unit) unit = 1;
        uint32_t pct = t[i] / unit;
        if (pct > 255u) pct = 255u;
        out |= pct << (i*8u);
    }
    return out;
}
static inline int soedoku_irq_gap(uint32_t elapsed, uint32_t budget)
{
    return budget && elapsed > budget + budget/2u;
}
#endif
