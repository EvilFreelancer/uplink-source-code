#ifndef ECLIPSE_HIT_TEST_H
#define ECLIPSE_HIT_TEST_H

// Buttons are visited from front to back. Only use the margin if nothing
// actually occupies the pointer position. Keep the frontmost button on ties.
class EclHitTest {
    int x, y;
    int best = 33;
public:
    EclHitTest(int x, int y) : x(x), y(y) {}

    bool consider(int left, int top, int width, int height, bool smallIcon)
    {
        if (width <= 0 || height <= 0) return false;
        int dx = x < left ? left - x : x >= left + width ? x - left - width + 1 : 0;
        int dy = y < top ? top - y : y >= top + height ? y - top - height + 1 : 0;
        const int margin = smallIcon ? (height == 13 ? 4 : 3) : 0;
        if (dx > margin || dy > margin) return false;
        const int distance = dx * dx + dy * dy;
        if (distance >= best) return false;
        best = distance;
        return true;
    }

    bool direct() const { return best == 0; }
};

#endif
