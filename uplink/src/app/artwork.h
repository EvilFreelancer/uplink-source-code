#pragma once

class Image;

// Draw stock button art in logical coordinates, at the display's pixel density.
void DrawInterfaceArt(const char *resource, Image *image, int x, int y, bool hover, bool pressed);
