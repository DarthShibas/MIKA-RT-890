// SPDX-License-Identifier: MIT
// The few functions of the C library which the firmware needs, for clang and the Cortex-M4
#include <stddef.h>
#include <stdint.h>

#define NOLOOP __attribute__((no_builtin))	// or clang turns the loops into calls of themselves

NOLOOP void *memcpy(void *restrict d,const void *restrict s,size_t n){uint8_t *a=d;const uint8_t *b=s;
	if(!(((uintptr_t)a|(uintptr_t)b)&3))for(;n>=4;n-=4,a+=4,b+=4)*(uint32_t*)a=*(const uint32_t*)b;
	while(n--)*a++=*b++;return d;}
NOLOOP void *memset(void *d,int c,size_t n){uint8_t *a=d;while(n&&((uintptr_t)a&3)){*a++=(uint8_t)c;n--;}uint32_t w=(uint8_t)c*0x01010101u;for(;n>=4;n-=4,a+=4)*(uint32_t*)a=w;while(n--)*a++=(uint8_t)c;return d;}
NOLOOP int memcmp(const void *x,const void *y,size_t n){const uint8_t *a=x,*b=y;for(;n--;a++,b++)if(*a!=*b)return *a-*b;return 0;}
NOLOOP size_t strlen(const char *s){const char *p=s;while(*p)p++;return (size_t)(p-s);}

// The names under which clang calls them
void __aeabi_memcpy(void *, const void *, size_t) __attribute__((alias("memcpy")));
void __aeabi_memcpy4(void *, const void *, size_t) __attribute__((alias("memcpy")));
void __aeabi_memcpy8(void *, const void *, size_t) __attribute__((alias("memcpy")));
void __aeabi_memset(void *d, size_t n, int c) { memset(d, c, n); }
void __aeabi_memset4(void *, size_t, int) __attribute__((alias("__aeabi_memset")));
void __aeabi_memclr(void *d, size_t n) { memset(d, 0, n); }
void __aeabi_memclr4(void *, size_t) __attribute__((alias("__aeabi_memclr")));
void __aeabi_memclr8(void *, size_t) __attribute__((alias("__aeabi_memclr")));
