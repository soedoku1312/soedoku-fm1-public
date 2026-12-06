/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "tribe/soedoku_perf.h"
int main(void) {
 uint32_t t[3]={167160,83580,27860};
 assert(soedoku_profile_pack(t,278600)==(60u|(30u<<8)|(10u<<16)));
 assert(soedoku_profile_pack(t,0)==0);
 t[0]=UINT32_MAX;t[1]=0;t[2]=2786;
 assert(soedoku_profile_pack(t,278600)==(255u|(1u<<16)));
 assert(!soedoku_irq_gap(278600,278600));
 assert(!soedoku_irq_gap(417900,278600));
 assert(soedoku_irq_gap(417901,278600));
 assert(soedoku_irq_gap((uint32_t)(100u-0xfff00000u),278600));
 assert(!soedoku_irq_gap((uint32_t)(100u-0xfffffff0u),278600));
 puts("PASS diagnostic packing, saturation, zero budget, IRQ gap threshold and timer rollover arithmetic");
 return 0;
}
