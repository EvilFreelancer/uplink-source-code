#include <SDL.h>

// Model a 2x backing store only for the Linux settings persistence test.
void SDL_GL_GetDrawableSize(SDL_Window *window, int *width, int *height)
{
    SDL_GetWindowSize(window, width, height);
    if (width) *width *= 2;
    if (height) *height *= 2;
}
