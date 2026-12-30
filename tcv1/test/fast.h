// The same "ignore numbers too small to hear" setting the plugin runs with. Without it, fading tails make the tests crawl
#pragma once
#include <cstdint>
#if defined(__SSE2__)
#include <xmmintrin.h>
static const bool fastNumbers = (_mm_setcsr(_mm_getcsr() | 0x8040), true);
#elif defined(__aarch64__)
static const bool fastNumbers = [] { uint64_t x; __asm__ volatile("mrs %0, fpcr" : "=r"(x)); x |= uint64_t(1) << 24; __asm__ volatile("msr fpcr, %0" : : "r"(x)); return true; }();
#endif
