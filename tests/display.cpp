#include "interface/localinterface/worldmap/rectangle.h"
#include "../lib/gucci/input.h"
#include <cstdio>

int main()
{
    const int resolutions[][2] = {
        {640,480}, {800,600}, {1024,768}, {1280,720}, {1366,768},
        {1920,1080}, {2560,1080}, {3440,1440}, {3840,2160}, {5120,1440}
    };
    for (const auto &size : resolutions) {
        MapRectangle map = FitWorldMap(size[0], size[1]);
        int right = size[0] - map.x2() - 1;
        int error = map.width * 316 - map.height * 595;
        if (map.x1 < 23 || right < map.x1 || right > map.x1 + 1 ||
            map.width < 594 || map.y1 != 50 || map.y2() + 100 >= size[1] ||
            error <= -316 || error >= 595) {
            std::fprintf(stderr, "Invalid map for %dx%d\n", size[0], size[1]);
            return 1;
        }
    }
    if (!(FitWorldMap(1024, 768) == MapRectangle(23, 50, 978, 519))) return 2;
    if (MapPixel(200, 0, 800, 1) != 200 || MapPixel(300, .25f, 800, 2) != 200 ||
        MapPixel(400, .375f, 800, 4) != 400) return 3;
    if (GciPixel(700, 1600, 3200) != 1400 || GciPixel(200, 800, 800) != 200 ||
        GciPixel(3, 800, 1200) != 4) return 4;
    const unsigned char input[] = "a\xc3\xa9\xc2\xa3\xe2\x82\xacZ";
    const unsigned char *p = input;
    const unsigned char expected[] = {'a', 233, 163, 'Z'};
    unsigned n = 0;
    while (*p) {
        unsigned char key = GciLatin1(p);
        if (key && (n >= sizeof(expected) || expected[n++] != key)) return 5;
    }
    return n == sizeof(expected) ? 0 : 6;
}
