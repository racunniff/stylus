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
#define IN_LINE         1
#define IN_OBJ          2
#define IN_LINE1        4

#define ISOL    IN_OBJ
#define THIN    IN_LINE|IN_LINE1
#define THK2    IN_OBJ|IN_LINE
#define THK3    IN_OBJ|IN_LINE
#define THK4    IN_OBJ
#define THK5    IN_OBJ
#define CAP1    IN_LINE|IN_LINE1
#define CAP2    IN_OBJ|IN_LINE
#define CAP3    IN_OBJ
#define CRN2    IN_LINE|IN_LINE1
#define CRN3    IN_LINE|IN_LINE1
#define CRN4    IN_LINE|IN_LINE1
#define BORD    IN_OBJ
#define CENT    IN_OBJ

unsigned char
    IsThin[256] = {
        ISOL,   /* 00000000 T:0 M:0 */
        CAP1,   /* 00000001 T:1 M:1 */
        CAP1,   /* 00000010 T:1 M:1 */
        CAP2,   /* 00000011 T:1 M:2 */
        CAP1,   /* 00000100 T:1 M:1 */
        CRN2,   /* 00000101 T:2 M:1 */
        CAP2,   /* 00000110 T:1 M:2 */
        CAP3,   /* 00000111 T:1 M:3 */
        CAP1,   /* 00001000 T:1 M:1 */
        THIN,   /* 00001001 T:2 M:1 */
        THIN,   /* 00001010 T:2 M:1 */
        THK2,   /* 00001011 T:2 M:2 */
        CAP2,   /* 00001100 T:1 M:2 */
        THK2,   /* 00001101 T:2 M:2 */
        CAP3,   /* 00001110 T:1 M:3 */
        BORD,   /* 00001111 T:1 M:4 */
        CAP1,   /* 00010000 T:1 M:1 */
        THIN,   /* 00010001 T:2 M:1 */
        THIN,   /* 00010010 T:2 M:1 */
        THK2,   /* 00010011 T:2 M:2 */
        CRN2,   /* 00010100 T:2 M:1 */
        CRN3,   /* 00010101 T:3 M:1 */
        THK2,   /* 00010110 T:2 M:2 */
        THK3,   /* 00010111 T:2 M:3 */
        CAP2,   /* 00011000 T:1 M:2 */
        THK2,   /* 00011001 T:2 M:2 */
        THK2,   /* 00011010 T:2 M:2 */
        THK2,   /* 00011011 T:2 M:2 */
        CAP3,   /* 00011100 T:1 M:3 */
        THK3,   /* 00011101 T:2 M:3 */
        BORD,   /* 00011110 T:1 M:4 */
        BORD,   /* 00011111 T:1 M:5 */
        CAP1,   /* 00100000 T:1 M:1 */
        THIN,   /* 00100001 T:2 M:1 */
        THIN,   /* 00100010 T:2 M:1 */
        THK2,   /* 00100011 T:2 M:2 */
        THIN,   /* 00100100 T:2 M:1 */
        THIN,   /* 00100101 T:3 M:1 */
        THK2,   /* 00100110 T:2 M:2 */
        THK3,   /* 00100111 T:2 M:3 */
        THIN,   /* 00101000 T:2 M:1 */
        THIN,   /* 00101001 T:3 M:1 */
        THIN,   /* 00101010 T:3 M:1 */
        THK2,   /* 00101011 T:3 M:2 */
        THK2,   /* 00101100 T:2 M:2 */
        THK2,   /* 00101101 T:3 M:2 */
        THK3,   /* 00101110 T:2 M:3 */
        THK4,   /* 00101111 T:2 M:4 */
        CAP2,   /* 00110000 T:1 M:2 */
        THK2,   /* 00110001 T:2 M:2 */
        THK2,   /* 00110010 T:2 M:2 */
        THK2,   /* 00110011 T:2 M:2 */
        THK2,   /* 00110100 T:2 M:2 */
        THK2,   /* 00110101 T:3 M:2 */
        THK2,   /* 00110110 T:2 M:2 */
        THK3,   /* 00110111 T:2 M:3 */
        CAP3,   /* 00111000 T:1 M:3 */
        THK3,   /* 00111001 T:2 M:3 */
        THK3,   /* 00111010 T:2 M:3 */
        THK3,   /* 00111011 T:2 M:3 */
        BORD,   /* 00111100 T:1 M:4 */
        THK4,   /* 00111101 T:2 M:4 */
        BORD,   /* 00111110 T:1 M:5 */
        BORD,   /* 00111111 T:1 M:6 */
        CAP1,   /* 01000000 T:1 M:1 */
        CRN2,   /* 01000001 T:2 M:1 */
        THIN,   /* 01000010 T:2 M:1 */
        THK2,   /* 01000011 T:2 M:2 */
        THIN,   /* 01000100 T:2 M:1 */
        CRN3,   /* 01000101 T:3 M:1 */
        THK2,   /* 01000110 T:2 M:2 */
        THK3,   /* 01000111 T:2 M:3 */
        THIN,   /* 01001000 T:2 M:1 */
        THIN,   /* 01001001 T:3 M:1 */
        THIN,   /* 01001010 T:3 M:1 */
        THK2,   /* 01001011 T:3 M:2 */
        THK2,   /* 01001100 T:2 M:2 */
        THK2,   /* 01001101 T:3 M:2 */
        THK3,   /* 01001110 T:2 M:3 */
        THK4,   /* 01001111 T:2 M:4 */
        CRN2,   /* 01010000 T:2 M:1 */
        CRN3,   /* 01010001 T:3 M:1 */
        THIN,   /* 01010010 T:3 M:1 */
        THK2,   /* 01010011 T:3 M:2 */
        CRN3,   /* 01010100 T:3 M:1 */
        CRN4,   /* 01010101 T:4 M:1 */
        THK2,   /* 01010110 T:3 M:2 */
        THK3,   /* 01010111 T:3 M:3 */
        THK2,   /* 01011000 T:2 M:2 */
        THK2,   /* 01011001 T:3 M:2 */
        THK2,   /* 01011010 T:3 M:2 */
        THK2,   /* 01011011 T:3 M:2 */
        THK3,   /* 01011100 T:2 M:3 */
        THK3,   /* 01011101 T:3 M:3 */
        THK4,   /* 01011110 T:2 M:4 */
        THK5,   /* 01011111 T:2 M:5 */
        CAP2,   /* 01100000 T:1 M:2 */
        THK2,   /* 01100001 T:2 M:2 */
        THK2,   /* 01100010 T:2 M:2 */
        THK2,   /* 01100011 T:2 M:2 */
        THK2,   /* 01100100 T:2 M:2 */
        THK2,   /* 01100101 T:3 M:2 */
        THK2,   /* 01100110 T:2 M:2 */
        THK3,   /* 01100111 T:2 M:3 */
        THK2,   /* 01101000 T:2 M:2 */
        THK2,   /* 01101001 T:3 M:2 */
        THK2,   /* 01101010 T:3 M:2 */
        THK2,   /* 01101011 T:3 M:2 */
        THK2,   /* 01101100 T:2 M:2 */
        THK2,   /* 01101101 T:3 M:2 */
        THK3,   /* 01101110 T:2 M:3 */
        THK4,   /* 01101111 T:2 M:4 */
        CAP3,   /* 01110000 T:1 M:3 */
        THK3,   /* 01110001 T:2 M:3 */
        THK3,   /* 01110010 T:2 M:3 */
        THK3,   /* 01110011 T:2 M:3 */
        THK3,   /* 01110100 T:2 M:3 */
        THK3,   /* 01110101 T:3 M:3 */
        THK3,   /* 01110110 T:2 M:3 */
        THK3,   /* 01110111 T:2 M:3 */
        BORD,   /* 01111000 T:1 M:4 */
        THK4,   /* 01111001 T:2 M:4 */
        THK4,   /* 01111010 T:2 M:4 */
        THK4,   /* 01111011 T:2 M:4 */
        BORD,   /* 01111100 T:1 M:5 */
        THK5,   /* 01111101 T:2 M:5 */
        BORD,   /* 01111110 T:1 M:6 */
        BORD,   /* 01111111 T:1 M:7 */
        CAP1,   /* 10000000 T:1 M:1 */
        CAP2,   /* 10000001 T:1 M:2 */
        THIN,   /* 10000010 T:2 M:1 */
        CAP3,   /* 10000011 T:1 M:3 */
        THIN,   /* 10000100 T:2 M:1 */
        THK2,   /* 10000101 T:2 M:2 */
        THK2,   /* 10000110 T:2 M:2 */
        BORD,   /* 10000111 T:1 M:4 */
        THIN,   /* 10001000 T:2 M:1 */
        THK2,   /* 10001001 T:2 M:2 */
        THIN,   /* 10001010 T:3 M:1 */
        THK3,   /* 10001011 T:2 M:3 */
        THK2,   /* 10001100 T:2 M:2 */
        THK2,   /* 10001101 T:2 M:2 */
        THK3,   /* 10001110 T:2 M:3 */
        BORD,   /* 10001111 T:1 M:5 */
        THIN,   /* 10010000 T:2 M:1 */
        THK2,   /* 10010001 T:2 M:2 */
        THIN,   /* 10010010 T:3 M:1 */
        THK3,   /* 10010011 T:2 M:3 */
        THIN,   /* 10010100 T:3 M:1 */
        THK2,   /* 10010101 T:3 M:2 */
        THK2,   /* 10010110 T:3 M:2 */
        THK4,   /* 10010111 T:2 M:4 */
        THK2,   /* 10011000 T:2 M:2 */
        THK2,   /* 10011001 T:2 M:2 */
        THK2,   /* 10011010 T:3 M:2 */
        THK3,   /* 10011011 T:2 M:3 */
        THK3,   /* 10011100 T:2 M:3 */
        THK3,   /* 10011101 T:2 M:3 */
        THK4,   /* 10011110 T:2 M:4 */
        BORD,   /* 10011111 T:1 M:6 */
        THIN,   /* 10100000 T:2 M:1 */
        THK2,   /* 10100001 T:2 M:2 */
        THIN,   /* 10100010 T:3 M:1 */
        THK3,   /* 10100011 T:2 M:3 */
        THIN,   /* 10100100 T:3 M:1 */
        THK2,   /* 10100101 T:3 M:2 */
        THK2,   /* 10100110 T:3 M:2 */
        THK4,   /* 10100111 T:2 M:4 */
        THIN,   /* 10101000 T:3 M:1 */
        THK2,   /* 10101001 T:3 M:2 */
        THIN,   /* 10101010 T:4 M:1 */
        THK3,   /* 10101011 T:3 M:3 */
        THK2,   /* 10101100 T:3 M:2 */
        THK2,   /* 10101101 T:3 M:2 */
        THK3,   /* 10101110 T:3 M:3 */
        THK5,   /* 10101111 T:2 M:5 */
        THK2,   /* 10110000 T:2 M:2 */
        THK2,   /* 10110001 T:2 M:2 */
        THK2,   /* 10110010 T:3 M:2 */
        THK3,   /* 10110011 T:2 M:3 */
        THK2,   /* 10110100 T:3 M:2 */
        THK2,   /* 10110101 T:3 M:2 */
        THK2,   /* 10110110 T:3 M:2 */
        THK4,   /* 10110111 T:2 M:4 */
        THK3,   /* 10111000 T:2 M:3 */
        THK3,   /* 10111001 T:2 M:3 */
        THK3,   /* 10111010 T:3 M:3 */
        THK3,   /* 10111011 T:2 M:3 */
        THK4,   /* 10111100 T:2 M:4 */
        THK4,   /* 10111101 T:2 M:4 */
        THK5,   /* 10111110 T:2 M:5 */
        BORD,   /* 10111111 T:1 M:7 */
        CAP2,   /* 11000000 T:1 M:2 */
        CAP3,   /* 11000001 T:1 M:3 */
        THK2,   /* 11000010 T:2 M:2 */
        BORD,   /* 11000011 T:1 M:4 */
        THK2,   /* 11000100 T:2 M:2 */
        THK3,   /* 11000101 T:2 M:3 */
        THK2,   /* 11000110 T:2 M:2 */
        BORD,   /* 11000111 T:1 M:5 */
        THK2,   /* 11001000 T:2 M:2 */
        THK3,   /* 11001001 T:2 M:3 */
        THK2,   /* 11001010 T:3 M:2 */
        THK4,   /* 11001011 T:2 M:4 */
        THK2,   /* 11001100 T:2 M:2 */
        THK3,   /* 11001101 T:2 M:3 */
        THK3,   /* 11001110 T:2 M:3 */
        BORD,   /* 11001111 T:1 M:6 */
        THK2,   /* 11010000 T:2 M:2 */
        THK3,   /* 11010001 T:2 M:3 */
        THK2,   /* 11010010 T:3 M:2 */
        THK4,   /* 11010011 T:2 M:4 */
        THK2,   /* 11010100 T:3 M:2 */
        THK3,   /* 11010101 T:3 M:3 */
        THK2,   /* 11010110 T:3 M:2 */
        THK5,   /* 11010111 T:2 M:5 */
        THK2,   /* 11011000 T:2 M:2 */
        THK3,   /* 11011001 T:2 M:3 */
        THK2,   /* 11011010 T:3 M:2 */
        THK4,   /* 11011011 T:2 M:4 */
        THK3,   /* 11011100 T:2 M:3 */
        THK3,   /* 11011101 T:2 M:3 */
        THK4,   /* 11011110 T:2 M:4 */
        BORD,   /* 11011111 T:1 M:7 */
        CAP3,   /* 11100000 T:1 M:3 */
        BORD,   /* 11100001 T:1 M:4 */
        THK3,   /* 11100010 T:2 M:3 */
        BORD,   /* 11100011 T:1 M:5 */
        THK3,   /* 11100100 T:2 M:3 */
        THK4,   /* 11100101 T:2 M:4 */
        THK3,   /* 11100110 T:2 M:3 */
        BORD,   /* 11100111 T:1 M:6 */
        THK3,   /* 11101000 T:2 M:3 */
        THK4,   /* 11101001 T:2 M:4 */
        THK3,   /* 11101010 T:3 M:3 */
        THK5,   /* 11101011 T:2 M:5 */
        THK3,   /* 11101100 T:2 M:3 */
        THK4,   /* 11101101 T:2 M:4 */
        THK3,   /* 11101110 T:2 M:3 */
        BORD,   /* 11101111 T:1 M:7 */
        BORD,   /* 11110000 T:1 M:4 */
        BORD,   /* 11110001 T:1 M:5 */
        THK4,   /* 11110010 T:2 M:4 */
        BORD,   /* 11110011 T:1 M:6 */
        THK4,   /* 11110100 T:2 M:4 */
        THK5,   /* 11110101 T:2 M:5 */
        THK4,   /* 11110110 T:2 M:4 */
        BORD,   /* 11110111 T:1 M:7 */
        BORD,   /* 11111000 T:1 M:5 */
        BORD,   /* 11111001 T:1 M:6 */
        THK5,   /* 11111010 T:2 M:5 */
        BORD,   /* 11111011 T:1 M:7 */
        BORD,   /* 11111100 T:1 M:6 */
        BORD,   /* 11111101 T:1 M:7 */
        BORD,   /* 11111110 T:1 M:7 */
        CENT,   /* 11111111 T:0 M:8 */
    };
