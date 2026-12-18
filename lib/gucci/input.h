#ifndef GUCCI_INPUT_H
#define GUCCI_INPUT_H

inline int GciPixel(int position, int windowSize, int pixels)
{
    return static_cast<int>(static_cast<long long>(position) * pixels / windowSize);
}

// SDL supplies valid UTF-8. Game text fields store one byte per character.
inline unsigned char GciLatin1(const unsigned char *&p)
{
    unsigned char c = *p++;
    if (c >= 32 && c < 127) return c;
    if ((c == 0xc2 || c == 0xc3) && (*p & 0xc0) == 0x80) {
        unsigned char value = ((c & 3) << 6) | (*p++ & 63);
        if (value >= 160) return value;
    }
    return 0;
}

#endif
