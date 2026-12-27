/* Spelling of a float (§4.1), shared by the runtime (str(x)) and the compiler (constants computed
   at compile time, §5.2): both must give the same text. */
#ifndef MFOX_FLOAT_H
#define MFOX_FLOAT_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MFOX_FLOAT_TEXT 48

/* The shortest digits of a finite, non-zero d: the smallest precision p such that %.{p-1}e gives
   back d (the definition, kept from the first versions), computed exactly on big integers
   (Steele & White, Dragon4) instead of trying one printf and one strtod per precision. The digits
   are those of d correctly rounded to p digits (halves to even, like printf); p is the smallest
   length whose rounded value lies in the interval of the decimals that read back as d (bounds
   included when the mantissa is even, as strtod rounds halves to even). tests/t61_float_text
   checks that the text is the one of the search. */
#define BIG_LIMBS 48         /* 1536 bits: v, the gaps and 10^k stay below 1200 bits */

typedef struct {
    int n;                   /* limbs in use, the highest one not zero (0 for the value 0) */
    uint32_t d[BIG_LIMBS];
} Big;

static inline void big_set(Big *a, uint64_t v) {
    a->n = 0;
    while (v) {
        a->d[a->n++] = (uint32_t)v;
        v >>= 32;
    }
}

static inline void big_mul_small(Big *a, uint32_t m) {
    uint64_t carry = 0;
    for (int i = 0; i < a->n; i++) {
        uint64_t t = (uint64_t)a->d[i] * m + carry;
        a->d[i] = (uint32_t)t;
        carry = t >> 32;
    }
    if (carry) a->d[a->n++] = (uint32_t)carry;
}

static inline void big_shift_left(Big *a, int bits) {
    if (a->n == 0 || bits == 0) return;
    int words = bits / 32, rest = bits % 32;
    if (rest) {
        uint32_t carry = 0;
        for (int i = 0; i < a->n; i++) {
            uint32_t x = a->d[i];
            a->d[i] = (x << rest) | carry;
            carry = x >> (32 - rest);
        }
        if (carry) a->d[a->n++] = carry;
    }
    if (words) {
        memmove(a->d + words, a->d, (size_t)a->n * sizeof a->d[0]);
        memset(a->d, 0, (size_t)words * sizeof a->d[0]);
        a->n += words;
    }
}

static inline void big_mul_pow10(Big *a, int k) {
    while (k >= 9) {
        big_mul_small(a, 1000000000u);
        k -= 9;
    }
    static const uint32_t small[9] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000};
    if (k > 0) big_mul_small(a, small[k]);
}

static inline int big_cmp(const Big *a, const Big *b) {
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

/* a -= b, with a >= b */
static inline void big_sub(Big *a, const Big *b) {
    int64_t borrow = 0;
    for (int i = 0; i < a->n; i++) {
        int64_t t = (int64_t)a->d[i] - (i < b->n ? b->d[i] : 0) - borrow;
        borrow = t < 0;
        a->d[i] = (uint32_t)(t + (borrow << 32));
    }
    while (a->n > 0 && a->d[a->n - 1] == 0) a->n--;
}

/* out = a + b */
static inline void big_add(Big *out, const Big *a, const Big *b) {
    int n = a->n > b->n ? a->n : b->n;
    uint64_t carry = 0;
    for (int i = 0; i < n; i++) {
        uint64_t t = (uint64_t)(i < a->n ? a->d[i] : 0) + (i < b->n ? b->d[i] : 0) + carry;
        out->d[i] = (uint32_t)t;
        carry = t >> 32;
    }
    out->n = n;
    if (carry) out->d[out->n++] = (uint32_t)carry;
}

/* The digits of |d| (finite, not zero) and its exponent: d = d1.d2d3… x 10^exponent. */
static inline int mfox_shortest_digits(double d, char digits[24], int *exponent) {
    uint64_t bits;
    memcpy(&bits, &d, sizeof bits);
    int biased = (int)((bits >> 52) & 0x7FF);
    uint64_t f = bits & ((1ull << 52) - 1);
    int e;
    if (biased == 0) e = -1074;
    else {
        f |= 1ull << 52;
        e = biased - 1075;
    }
    bool even = (f & 1) == 0;
    bool boundary = f == (1ull << 52) && biased > 1;      /* the gap below is half the gap above */
    /* v = r / s, the interval is (v - mlo / s, v + mhi / s) */
    Big r, s, mhi, mlo;
    if (e >= 0) {
        big_set(&r, f);
        big_shift_left(&r, e + (boundary ? 2 : 1));
        big_set(&s, boundary ? 4 : 2);
        big_set(&mlo, 1);
        big_shift_left(&mlo, e);
        big_set(&mhi, 1);
        big_shift_left(&mhi, e + (boundary ? 1 : 0));
    } else {
        big_set(&r, f);
        big_shift_left(&r, boundary ? 2 : 1);
        big_set(&s, 1);
        big_shift_left(&s, (boundary ? 2 : 1) - e);
        big_set(&mlo, 1);
        big_set(&mhi, boundary ? 2 : 1);
    }
    /* scale so that 0.1 <= r / s < 1: d = (r / s) x 10^k */
    /* first guess from the binary exponent (no libm: the runtime is also linked without it):
       v is in [2^x, 2^(x+1)), and 78913 / 2^18 is just below log10(2); the loops below correct it */
    int x = e + 63 - __builtin_clzll(f);
    int k = ((x * 78913) >> 18) + 1;
    if (k >= 0) big_mul_pow10(&s, k);
    else {
        big_mul_pow10(&r, -k);
        big_mul_pow10(&mhi, -k);
        big_mul_pow10(&mlo, -k);
    }
    while (big_cmp(&r, &s) >= 0) {
        big_mul_small(&s, 10);
        k++;
    }
    for (;;) {
        Big t = r;
        big_mul_small(&t, 10);
        if (big_cmp(&t, &s) >= 0) break;
        r = t;
        big_mul_small(&mhi, 10);
        big_mul_small(&mlo, 10);
        k--;
    }
    int count = 0;
    Big t;
    for (;;) {
        big_mul_small(&r, 10);
        big_mul_small(&mhi, 10);
        big_mul_small(&mlo, 10);
        int digit = 0;
        while (big_cmp(&r, &s) >= 0) {
            big_sub(&r, &s);
            digit++;
        }
        digits[count++] = (char)('0' + digit);
        /* rounded to count digits: up if the rest is above a half, or a half and digit odd */
        big_add(&t, &r, &r);
        int half = big_cmp(&t, &s);
        bool up = half > 0 || (half == 0 && (digit & 1));
        bool inside;
        if (!up) {
            int c = big_cmp(&r, &mlo);                     /* below d by r */
            inside = c < 0 || (c == 0 && even);
        } else {
            big_add(&t, &r, &mhi);                         /* above d by s - r: s - r < mhi */
            int c = big_cmp(&t, &s);
            inside = c > 0 || (c == 0 && even);
        }
        if (inside || count == 17) {
            if (up) {
                int i = count - 1;
                while (i >= 0 && digits[i] == '9') digits[i--] = '0';
                if (i >= 0) digits[i]++;
                else {
                    digits[0] = '1';               /* 9.99… -> 10: one digit, the exponent grows */
                    count = 1;
                    k++;
                }
            }
            break;
        }
    }
    *exponent = k - 1;
    while (count > 1 && digits[count - 1] == '0') count--;
    return count;
}

/* Like Python: the shortest spelling that gives back the same number (0.1 -> "0.1"),
   always with a dot or an exponent (3.0 -> "3.0", 1e16 -> "1e+16"). Returns the length. */
/* The digits of the shortest spelling of a finite d, without sign or trailing zeros (at least one):
   d = ±0.d1 d2 d3… x 10^(exponent + 1), that is d1.d2d3… x 10^exponent. Returns their number;
   *negative: the sign bit (-0.0 included). Shared by str(x) and f"{x:.2}" (§7.7). */
static inline int mfox_float_digits(double d, char digits[24], int *exponent, int *negative) {
    *negative = signbit(d) != 0;
    if (d == 0.0) {
        digits[0] = '0';
        *exponent = 0;
        return 1;
    }
    return mfox_shortest_digits(d, digits, exponent);
}

/* The text of ±0.d1 d2 d3… x 10^(exponent + 1), as str(x) writes a float. Returns the length. */
static inline int mfox_layout_float(const char *digits, int count, int exponent, int negative, char buffer[MFOX_FLOAT_TEXT]) {
    int k = 0;
    if (negative) buffer[k++] = '-';
    if (exponent < -4 || exponent >= 16) {
        buffer[k++] = digits[0];
        if (count > 1) {
            buffer[k++] = '.';
            for (int i = 1; i < count; i++) buffer[k++] = digits[i];
        }
        k += snprintf(buffer + k, MFOX_FLOAT_TEXT - (size_t)k, "e%c%02d", exponent < 0 ? '-' : '+', abs(exponent));
    } else if (exponent < 0) {
        buffer[k++] = '0';
        buffer[k++] = '.';
        for (int i = -1; i > exponent; i--) buffer[k++] = '0';
        for (int i = 0; i < count; i++) buffer[k++] = digits[i];
    } else {
        for (int i = 0; i <= exponent; i++) buffer[k++] = i < count ? digits[i] : '0';
        buffer[k++] = '.';
        if (count > exponent + 1)
            for (int i = exponent + 1; i < count; i++) buffer[k++] = digits[i];
        else buffer[k++] = '0';
    }
    buffer[k] = '\0';
    return k;
}

static inline int mfox_format_float(double d, char buffer[MFOX_FLOAT_TEXT]) {
    if (isnan(d)) return snprintf(buffer, MFOX_FLOAT_TEXT, "nan");
    if (isinf(d)) return snprintf(buffer, MFOX_FLOAT_TEXT, d > 0 ? "inf" : "-inf");
    char digits[24];
    int exponent, negative;
    int count = mfox_float_digits(d, digits, &exponent, &negative);
    return mfox_layout_float(digits, count, exponent, negative, buffer);
}

/* An f32 (§4.1), written like a float, with the shortest digits that give back the same f32:
   str(f32(0.1)) is "0.1", not the 0.10000000149011612 of the float it holds. The smallest
   precision p (at most 9) such that %.{p-1}e reads back as f, with strtof. */
static inline int mfox_format_f32(float f, char buffer[MFOX_FLOAT_TEXT]) {
    if (isnan(f)) return snprintf(buffer, MFOX_FLOAT_TEXT, "nan");
    if (isinf(f)) return snprintf(buffer, MFOX_FLOAT_TEXT, f > 0 ? "inf" : "-inf");
    char digits[24];
    int count = 1, exponent = 0, negative = signbit(f) != 0;
    digits[0] = '0';
    if (f != 0.0f) {
        char text[40];
        for (int p = 1; p <= 9; p++) {
            snprintf(text, sizeof text, "%.*e", p - 1, (double)f);
            if (strtof(text, NULL) == f || p == 9) break;
        }
        const char *c = text + (text[0] == '-');
        count = 0;
        for (; *c && *c != 'e'; c++)
            if (*c != '.') digits[count++] = *c;
        exponent = *c == 'e' ? atoi(c + 1) : 0;
        while (count > 1 && digits[count - 1] == '0') count--;
    }
    return mfox_layout_float(digits, count, exponent, negative, buffer);
}

#endif
