/*
 * Copyright (c) 2022 Ross Cunniff
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <stdint.h>

void Bits0(void *src, void *dst, int size)
{
    uint8_t *pSrc = (uint8_t *)src, *pDst = (uint8_t *)dst, mask;

    for (int i = 0, mask = 0x80; i < size; i++) {
        pDst[i] = (*pSrc & mask) ? 1 : 0;
        mask >>= 1;
        if (!mask) {
            mask = 0x80;
            pSrc++;
        }
    }
}

#define BITS(n, msk) \
    void Bits##n(void *src, void *dst, int size) \
    { \
        uint8_t *pSrc = (uint8_t *)src, *pDst = (uint8_t *)dst, mask; \
        for (int i = 0, mask = 0x80; i < size; i++) { \
            if (*pSrc & mask) pDst[i] |= msk; \
            mask >>= 1; \
            if (!mask) { \
                mask = 0x80; \
                pSrc++; \
            } \
        } \
    }

BITS(1, 0x02)
BITS(2, 0x04)
BITS(3, 0x08)
BITS(4, 0x10)
BITS(5, 0x20)
BITS(6, 0x40)
BITS(7, 0x80)
