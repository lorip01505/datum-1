// APEX | Simulatore PC dell'interfaccia: sostituto minimo di Arduino.h (nessun hardware).
// Incluso anche dal codice C di LVGL (orologio): la parte C++ e' protetta.
#pragma once
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif
uint32_t millis(void);
uint32_t micros(void);
void delay(uint32_t ms);
#ifdef __cplusplus
}

#include <algorithm>

using std::max;
using std::min;

typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m) ((void)(m))

template <typename T, typename L, typename H>
inline T constrain(T v, L lo, H hi) {
    return v < T(lo) ? T(lo) : (v > T(hi) ? T(hi) : v);
}

struct EspClass {
    uint32_t getFreeHeap() { return 148 * 1024; }
};
extern EspClass ESP;

struct SerialClass {
    void println(const char *s) { puts(s); }
    int printf(const char *fmt, ...) {
        va_list a;
        va_start(a, fmt);
        int n = vprintf(fmt, a);
        va_end(a);
        return n;
    }
};
extern SerialClass Serial;
#endif
