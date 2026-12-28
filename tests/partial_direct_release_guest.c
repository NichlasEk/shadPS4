// SPDX-License-Identifier: GPL-2.0-or-later
// Release a physical range starting before the mapped portion.
#include <orbis/libkernel.h>
#include <stdio.h>
#include <stdint.h>
int main(void) {
 const size_t page=16384;
 off_t physical=0;
 void *view=0;
 int32_t prot=0;
 if(sceKernelAllocateDirectMemory(0,sceKernelGetDirectMemorySize(),4*page,page,3,&physical))return 1;
 if(sceKernelMapNamedDirectMemory(&view,3*page,3,0,physical+page,page,"partial-check"))return 2;
 volatile unsigned char *p=view;
 p[0]=11;p[page]=22;p[2*page]=33;
 if(sceKernelReleaseDirectMemory(physical,2*page))return 3;
 int first=sceKernelQueryMemoryProtection((void*)(p+page),0,0,&prot);
 printf("PARTIAL-PROBE remaining-page-readable=%d\n",first==0 && (prot&1));
 fflush(stdout);
 if(first || !(prot&1))return 4;
 if(p[page]!=22 || p[2*page]!=33)return 5;
 puts("PARTIAL-PROBE PASS");
 return 0;
}
