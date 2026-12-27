/* The PS2 pad's buttons, as the 16-bit value (first byte << 8 | second byte) of its report has them. */
#ifndef PAD_BITS_H
#define PAD_BITS_H
enum {
    BTN_SELECT = 0x0100, BTN_L3 = 0x0200, BTN_R3 = 0x0400, BTN_START = 0x0800,
    BTN_UP = 0x1000, BTN_RIGHT = 0x2000, BTN_DOWN = 0x4000, BTN_LEFT = 0x8000,
    BTN_L2 = 0x0001, BTN_R2 = 0x0002, BTN_L1 = 0x0004, BTN_R1 = 0x0008,
    BTN_TRIANGLE = 0x0010, BTN_CIRCLE = 0x0020, BTN_CROSS = 0x0040, BTN_SQUARE = 0x0080,
};
#endif
