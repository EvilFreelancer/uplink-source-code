#ifndef GUCCI_UI_SCALE_H
#define GUCCI_UI_SCALE_H

// Zero means automatic. Keep at least the original 640x480 layout available.
static const int GciScaleOptions[] = {0, 100, 125, 150, 175, 200, 250, 300};

struct GciUiScale {
    int width, height, percent;
    float x, y;

    GciUiScale(int pixelsW, int pixelsH, int requested)
        : width(pixelsW), height(pixelsH), percent(100), x(1), y(1)
    {
        // Auto targets a 720-unit high interface without reducing small displays.
        int target = requested > 0 ? requested : pixelsH * 100 / 720;
        for (int step : GciScaleOptions) {
            if (step >= 100 && step <= target && pixelsW * 100 >= 640 * step && pixelsH * 100 >= 480 * step)
                percent = step;
        }
        width = (pixelsW * 100 + percent / 2) / percent;
        height = (pixelsH * 100 + percent / 2) / percent;
        x = static_cast<float>(pixelsW) / width;
        y = static_cast<float>(pixelsH) / height;
    }
};

#endif
