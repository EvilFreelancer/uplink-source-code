#ifdef USE_SDL

#ifdef WIN32
#include <windows.h>
#else
#include <sys/time.h>
#include <sys/resource.h>
#endif

#include <list>
#include <string>
#include <iostream>

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "gucci.h"
#include "gucci_internal.h"
#include "input.h"

using namespace std;

#include "mmgr.h"

#define GciAbs(num) (((num)>0)?(num):-(num))


static SDL_Window *screen = NULL;
static SDL_GLContext glContext = NULL;
static int windowW, windowH, drawableW, drawableH;
GciUiScale gciUi(640, 480, 100);

void GciSetUiScale(int percent, int &width, int &height)
{
  gciUi = GciUiScale(drawableW, drawableH, percent);
  width = gciUi.width;
  height = gciUi.height;
}

void GciClipRect(int x, int y, int width, int height)
{
  // Convert the shared edges, then flip from top-left UI to bottom-left OpenGL.
  int left = SDL_roundf(x * gciUi.x);
  int right = SDL_roundf((x + width) * gciUi.x);
  int top = SDL_roundf(y * gciUi.y);
  int bottom = SDL_roundf((y + height) * gciUi.y);
  glScissor(left, drawableH - bottom, right - left, bottom - top);
}

void GciWindowSize(int *width, int *height)
{
  *width = windowW;
  *height = windowH;
}

static void toUi(int &x, int &y)
{
  x = GciPixel(x, windowW, gciUi.width);
  y = GciPixel(y, windowH, gciUi.height);
}

static unsigned _GciGetAccurateTime ();

static bool _GciIsInitGraphicsLibrary = false;

static int sdlKeyToGucci(int key)
{
  switch (key) {
  case SDLK_F1: return GCI_KEY_F1;
  case SDLK_F2: return GCI_KEY_F2;
  case SDLK_F3: return GCI_KEY_F3;
  case SDLK_F4: return GCI_KEY_F4;
  case SDLK_F5: return GCI_KEY_F5;
  case SDLK_F6: return GCI_KEY_F6;
  case SDLK_F7: return GCI_KEY_F7;
  case SDLK_F8: return GCI_KEY_F8;
  case SDLK_F9: return GCI_KEY_F9;
  case SDLK_F10: return GCI_KEY_F10;
  case SDLK_F11: return GCI_KEY_F11;
  case SDLK_F12: return GCI_KEY_F12;
  default: return 1000 + key;
  }
}

static int sdlButtonToGucci(int button)
{
  switch (button) {
  case SDL_BUTTON_LEFT: return GCI_LEFT_BUTTON;
  case SDL_BUTTON_MIDDLE: return GCI_MIDDLE_BUTTON;
  case SDL_BUTTON_RIGHT: return GCI_RIGHT_BUTTON;
  default: return GCI_UNKNOWN;
  }
}

static int sdlMouseEventToGucci(int eventType)
{
  switch (eventType) {
  case SDL_MOUSEBUTTONDOWN: return GCI_DOWN;
  case SDL_MOUSEBUTTONUP: return GCI_UP;
  default: return GCI_UNKNOWN;
  }
}

char *GciInitGraphicsLibrary ( int graphics_flags )
{
  bool debugging = (graphics_flags & GCI_DEBUGSTART) != 0;

  if ( debugging ) printf ( "Initialising SDL..." );
  SDL_SetMainReady();
  //if ((SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==-1)) { 
#ifdef _DEBUG
  if ((SDL_Init(SDL_INIT_VIDEO|SDL_INIT_NOPARACHUTE)==-1)) { 
#else
  if ((SDL_Init(SDL_INIT_VIDEO)==-1)) { 
#endif
    //printf("Could not initialize SDL: %s.\n", SDL_GetError());
    //exit(-1);
    char message[] = "Could not initialize SDL: %s.";
    char *errorMessage = NULL;
    const char *sdlErrorMessage = SDL_GetError ();
	size_t sizeErrorMessage = sizeof ( message ) + strlen ( sdlErrorMessage ) + 1;
    errorMessage = new char [ sizeErrorMessage ];
#ifdef WIN32
	_snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#else
	snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#endif
	errorMessage [ sizeErrorMessage - 1 ] = '\0';
	return errorMessage;
  }
  if ( debugging ) printf ( "done\n ");

  _GciIsInitGraphicsLibrary = true;
  return NULL;
}

bool GciDesktopSize(int *width, int *height)
{
  if (!width || !height || !SDL_WasInit(SDL_INIT_VIDEO)) return false;
  SDL_DisplayMode mode;
  if (SDL_GetDesktopDisplayMode(0, &mode) != 0) return false;
  *width = mode.w;
  *height = mode.h;
  return true;
}

static char *GciVideoError(const char *detail)
{
  const char *prefix = "Could not initialize SDL Video: ";
  char *message = new char[strlen(prefix) + strlen(detail) + 2];
  sprintf(message, "%s%s.", prefix, detail);
  return message;
}

char *GciInitGraphics( const char *caption, int graphics_flags, int &screenWidth, int &screenHeight,
                      int screenDepth, int screenRefresh, int argc, char *argv[] )
{
  (void)argc;
  (void)argv;
  SDL_DisplayMode desktop;
  if (SDL_GetDesktopDisplayMode(0, &desktop) != 0) return GciVideoError(SDL_GetError());
  if (screenDepth == -1) screenDepth = SDL_BITSPERPIXEL(desktop.format);
  if (graphics_flags & GCI_DOUBLE) SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  if (graphics_flags & GCI_RGB) {
    int bits = screenDepth >= 24 ? 8 : 5;
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, bits);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, bits);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, bits);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
  }
  screen = SDL_CreateWindow(caption, SDL_WINDOWPOS_CENTERED_DISPLAY(0), SDL_WINDOWPOS_CENTERED_DISPLAY(0),
                            screenWidth, screenHeight, SDL_WINDOW_OPENGL);
  if (!screen) return GciVideoError(SDL_GetError());
  if ((graphics_flags & GCI_FULLSCREEN) && screenWidth == desktop.w && screenHeight == desktop.h && screenRefresh <= 0) {
    if (SDL_SetWindowFullscreen(screen, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
      char *error = GciVideoError(SDL_GetError());
      SDL_DestroyWindow(screen);
      screen = NULL;
      return error;
    }
  } else if (graphics_flags & GCI_FULLSCREEN) {
    SDL_DisplayMode requested = desktop, closest;
    requested.w = screenWidth;
    requested.h = screenHeight;
    requested.refresh_rate = screenRefresh > 0 ? screenRefresh : 0;
    if (!SDL_GetClosestDisplayMode(0, &requested, &closest) ||
        closest.w != screenWidth || closest.h != screenHeight ||
        SDL_SetWindowDisplayMode(screen, &closest) != 0 ||
        SDL_SetWindowFullscreen(screen, SDL_WINDOW_FULLSCREEN) != 0) {
      char *error = GciVideoError("requested fullscreen resolution is unavailable");
      SDL_DestroyWindow(screen);
      screen = NULL;
      return error;
    }
  }
  glContext = SDL_GL_CreateContext(screen);
  if (!glContext) {
    char *error = GciVideoError(SDL_GetError());
    SDL_DestroyWindow(screen);
    screen = NULL;
    return error;
  }
  SDL_GetWindowSize(screen, &windowW, &windowH);
  SDL_GL_GetDrawableSize(screen, &drawableW, &drawableH);
  if (windowW <= 0 || windowH <= 0 || drawableW < 640 || drawableH < 480) {
    SDL_GL_DeleteContext(glContext);
    glContext = NULL;
    SDL_DestroyWindow(screen);
    screen = NULL;
    return GciVideoError("the game requires a drawable of at least 640x480");
  }
  GciSetUiScale(100, screenWidth, screenHeight);
  glViewport(0, 0, drawableW, drawableH);
  SDL_StartTextInput();
  return NULL;
}

extern int gci_defaultfont; // The default Gucci style

void GciFallbackDrawText ( int x, int y, char *text, int STYLE )
{
  static bool inside = false;

  if (!inside) {
    inside = true;
    GciDrawText(x, y, text, gci_defaultfont);
    inside = false;
  }
  else {
    // We recursed back here, not even the
    // default font is supported!
    abort();
  }
}

int GciFallbackTextWidth ( char *text, int STYLE )
{
  static bool inside = false;

  if (!inside) {
    inside = true;
    int result = GciTextWidth(text, gci_defaultfont);
    inside = false;
    return result;
  }
  else {
    // We recursed back here, not even the 
    // default font is supported!
    abort();
    return 0;
  }
}

#define GUCCI_FUNC(Function) \
static Gci##Function##FuncT *gci##Function##HandlerP = 0; \
void Gci##Function##Func( Gci##Function##FuncT * f) \
{ \
    gci##Function##HandlerP = f; \
}

GUCCI_FUNC(Display);
GUCCI_FUNC(Motion);
GUCCI_FUNC(PassiveMotion);
GUCCI_FUNC(Keyboard);
GUCCI_FUNC(Idle);
GUCCI_FUNC(Reshape);
GUCCI_FUNC(Mouse);
GUCCI_FUNC(Special);

static bool gciRedisplay = true;
static bool displayDamaged = false;
static bool finished = false;

bool GciLayerDamaged()
{
  return displayDamaged;
}

static std::string screenshotPath;
static void saveBackBuffer(const char *file);

void GciSaveScreenshot(const char *file)
{
  if (screen && glContext && file) screenshotPath = file;
}

void GciSwapBuffers()
{
  // The contents of the back buffer are undefined after swapping.
  if (!screenshotPath.empty()) {
    saveBackBuffer(screenshotPath.c_str());
    screenshotPath.clear();
  }
  SDL_GL_SwapWindow(screen);
  displayDamaged = false;
}

void GciPostRedisplay()
{
  gciRedisplay = displayDamaged = true;
}

class Callback {
public:
  Callback(unsigned duration, GciCallbackT *callback, int value)
    : callback(callback), value(value)
  {
    expiryTime = SDL_GetTicks() + duration;
  };

  bool expired() {
    return static_cast<Sint32>(SDL_GetTicks() - expiryTime) >= 0;
  };

  void invoke();

private:
  GciCallbackT *callback;
  int value;
  unsigned expiryTime;
};

typedef list<Callback *> TimerList;
static TimerList timerEvents;

static void GciProcessTimerEvents()
{
  for (TimerList::iterator i = timerEvents.begin(); i != timerEvents.end(); ) {
    Callback *c = *i;
    if (c->expired()) {
      i = timerEvents.erase(i);
      c->invoke();
      delete c;
    }
    else
      i++;
  }
}

void Callback::invoke()
{
  (*callback)(value);
};

void GciTimerFunc(unsigned int millis, GciCallbackT *callback, int value)
{
  timerEvents.push_back(new Callback(millis, callback, value));
}

void GciMainLoop()
{
  finished = false;

  unsigned lastFrameTime = _GciGetAccurateTime();
  unsigned frameRate = 35;
  unsigned framePeriod = 1000 / frameRate;

  while (!finished) {
//     unsigned now = _GciGetAccurateTime();
//     unsigned frameDuration = now - lastFrameTime;

//     if (frameDuration > framePeriod) {
//       lastFrameTime = now;
    if (gciDisplayHandlerP)
	(*gciDisplayHandlerP)();

    SDL_Event event;

    /* Check for events */
    while(SDL_PollEvent(&event) && !finished){  /* Loop until there are no events left on the queue */
      switch(event.type){  /* Process the appropiate event type */
      case SDL_KEYDOWN: {
        int x, y;
        SDL_GetMouseState(&x, &y);
        toUi(x, y);
        SDL_Keycode key = event.key.keysym.sym;
        unsigned char control = 0;
        if (key == SDLK_RETURN || key == SDLK_KP_ENTER) control = 13;
        else if (key == SDLK_BACKSPACE) control = 8;
        else if (key == SDLK_TAB) control = 9;
        else if (key == SDLK_ESCAPE) control = 27;
        else if (key == SDLK_DELETE) control = 127;
        if (control) {
          if (gciKeyboardHandlerP) (*gciKeyboardHandlerP)(control, x, y);
        } else if (!((key >= SDLK_SPACE && key <= SDLK_z) ||
                     (key >= SDLK_KP_1 && key <= SDLK_KP_0) ||
                     key == SDLK_KP_PERIOD || key == SDLK_KP_PLUS ||
                     key == SDLK_KP_MINUS || key == SDLK_KP_MULTIPLY ||
                     key == SDLK_KP_DIVIDE || key == SDLK_KP_EQUALS)) {
          if (gciSpecialHandlerP) (*gciSpecialHandlerP)(sdlKeyToGucci(key), x, y);
        }
        break;
      }
      case SDL_TEXTINPUT: {
        int x, y;
        SDL_GetMouseState(&x, &y);
        toUi(x, y);
        const unsigned char *p = reinterpret_cast<const unsigned char *>(event.text.text);
        while (*p) {
          unsigned char key = GciLatin1(p);
          if (key && gciKeyboardHandlerP) (*gciKeyboardHandlerP)(key, x, y);
        }
        break;
      }
      case SDL_MOUSEMOTION: {
        int x = event.motion.x, y = event.motion.y;
        toUi(x, y);
        if (gciMotionHandlerP) (*gciMotionHandlerP)(x, y);
        if (gciPassiveMotionHandlerP) (*gciPassiveMotionHandlerP)(x, y);
        break;
      }
      case SDL_MOUSEBUTTONDOWN:
      case SDL_MOUSEBUTTONUP: {
        int x = event.button.x, y = event.button.y;
        toUi(x, y);
        if (gciMouseHandlerP)
          (*gciMouseHandlerP)(sdlButtonToGucci(event.button.button), sdlMouseEventToGucci(event.button.type), x, y);
        break;
      }
      case SDL_QUIT:
	finished = true;
	break;
      case SDL_WINDOWEVENT:
        if (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
            event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
            event.window.event == SDL_WINDOWEVENT_RESTORED)
          displayDamaged = true;
        break;
      default: /* Report an unhandled event */
	break;
      }
    }

	if ( !finished ) {
		/* Let other processes run */
		// SDL_Delay(1);

		GciProcessTimerEvents();

		if (gciIdleHandlerP)
		  (*gciIdleHandlerP)();

	//     if (!gciRedisplay) {
	// 	    SDL_WaitEvent(&event);
	// 	    SDL_PushEvent(&event);
	//     }
	}
  }
}

void GciRestoreScreenSize()
{
  if ( _GciIsInitGraphicsLibrary && SDL_WasInit(SDL_INIT_VIDEO) ) {
    screenshotPath.clear();
    SDL_StopTextInput();
    if (glContext) SDL_GL_DeleteContext(glContext);
    glContext = NULL;
    if (screen) SDL_DestroyWindow(screen);
    screen = NULL;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }
  _GciIsInitGraphicsLibrary = false;
  finished = true;
}

void GciStoreScreenSize ()
{
}

bool GciSetScreenSize ( int width, int height,
                        int bpp, int refresh )
{
  return true;
}

void GciResizeGlut ( int width, int height )
{
}

void GciRestoreGlut()
{
}

static unsigned _GciGetAccurateTime ()
{

#ifdef WIN32

	static bool supportsHighResTime = false;
	static bool initted = false;

	static LARGE_INTEGER frequency;
	static LARGE_INTEGER firstPerformanceCount;
	static DWORD firstTickCount = 0;

	if ( !initted ) {
		initted = true;

		if ( QueryPerformanceFrequency ( &frequency ) && 
		     QueryPerformanceCounter ( &firstPerformanceCount ) ) {

			supportsHighResTime = true;
		}
		else {
			firstTickCount = GetTickCount();
		}
	}

	if ( supportsHighResTime ) {
		LARGE_INTEGER performanceCount;
		QueryPerformanceCounter ( &performanceCount );

		return (unsigned) ( 1000 * ( performanceCount.QuadPart - firstPerformanceCount.QuadPart ) / frequency.QuadPart );
	}
	else {
		return GetTickCount() - firstTickCount;
	}

	/*
	//return 1000 * ( (float) clock () / (float) CLOCKS_PER_SEC );

	LARGE_INTEGER lpFrequency;
	LARGE_INTEGER lpPerformanceCount;
	if ( QueryPerformanceFrequency ( &lpFrequency ) != 0 && QueryPerformanceCounter ( &lpPerformanceCount ) != 0 ) {

		return (unsigned) ( ( lpPerformanceCount.QuadPart * 1000 ) / lpFrequency.QuadPart );

	}

	return GetTickCount ();
	*/

#else

	// Linux version

	static bool initted = false; 
	static struct timeval startTime; 
	struct timeval tv; 
  
	if (!initted) { 
		initted = true; 
		gettimeofday(&startTime, NULL); 
		return 0; 
	} 

	gettimeofday(&tv, NULL); 
  
	long diff_usec = tv.tv_usec - startTime.tv_usec; 
	if (diff_usec < 0) { 
		diff_usec += 1000000; 
		tv.tv_sec --; 
	} 
	long diff_sec = tv.tv_sec - startTime.tv_sec; 

	return 1000 * diff_sec + diff_usec / 1000; 

#endif

}


static void GciAddScreenMode(GciScreenModeList *modes, int w, int h)
{
  if (w < 640 || h < 480 || w > 16384 || h > 16384) return;
  for (int i = 0; i < modes->Size(); ++i)
    if (modes->GetData(i)->w == (unsigned)w && modes->GetData(i)->h == (unsigned)h) return;
  GciScreenMode *mode = new GciScreenMode;
  mode->w = w;
  mode->h = h;
  modes->PutData(mode);
}

GciScreenModeList *GciListScreenModes(bool fullscreen) {
  GciScreenModeList *modes = new GciScreenModeList;
  int w = 1024, h = 768;
  if (GciDesktopSize(&w, &h)) GciAddScreenMode(modes, w, h);
  if (!fullscreen && windowW <= w && windowH <= h) GciAddScreenMode(modes, windowW, windowH);
  const int count = SDL_GetNumDisplayModes(0);
  for (int i = 0; i < count; ++i) {
    SDL_DisplayMode display;
    if (SDL_GetDisplayMode(0, i, &display) == 0 &&
        (fullscreen || (display.w <= w && display.h <= h)))
      GciAddScreenMode(modes, display.w, display.h);
  }
  if (fullscreen) return modes;
  static const int common[][2] = {
    {640,480}, {800,600}, {1024,768}, {1280,720}, {1280,800},
    {1280,1024}, {1366,768}, {1440,900}, {1600,900}, {1680,1050},
    {1920,1080}, {1920,1200}, {2560,1440}, {3840,2160}
  };
  for (unsigned i = 0; i < sizeof(common)/sizeof(common[0]); ++i)
    if (common[i][0] <= w && common[i][1] <= h)
      GciAddScreenMode(modes, common[i][0], common[i][1]);
  return modes;
}

GciScreenMode *GciGetClosestScreenMode ( int width, int height ) {
  GciScreenMode *mode = new GciScreenMode;
  // Zero selects the desktop on first launch. A saved mode can vanish after a monitor change.
  int w, h;
  if (!GciDesktopSize(&w, &h)) { w = 1024; h = 768; }
  SDL_DisplayMode wanted = {}, match;
  wanted.w = width;
  wanted.h = height;
  if (width >= 640 && height >= 480 && width <= 16384 && height <= 16384 &&
      SDL_GetClosestDisplayMode(0, &wanted, &match) &&
      match.w == width && match.h == height) {
    w = width;
    h = height;
  }
  mode->w = w;
  mode->h = h;
  return mode;
}

void GciDeleteScreenModeArrayData(GciScreenModeList *modes) {

	if (modes == NULL) return;

	for ( int i = 0; i < modes->Size(); ++i )
		if ( modes->ValidIndex( i ) )
			if ( modes->GetData( i ) )
				delete modes->GetData( i );
	modes->Empty();
}

static void saveBackBuffer(const char *file) {

	SDL_Surface *temp;
	unsigned char *pixels;
	int i;

	if (!screen || !glContext) return;
	int w, h;
	SDL_GL_GetDrawableSize(screen, &w, &h);
		
	temp = SDL_CreateRGBSurface(0, w, h, 24,
#if SDL_BYTEORDER == SDL_LIL_ENDIAN
	0x000000FF, 0x0000FF00, 0x00FF0000, 0
#else
	0x00FF0000, 0x0000FF00, 0x000000FF, 0
#endif
	);
	if (temp == NULL)
		return;

	pixels = (unsigned char *)malloc(3 * w * h);
	if (pixels == NULL)
	{
		SDL_FreeSurface(temp);
		return;
	}

	GLint packAlignment;
	glGetIntegerv(GL_PACK_ALIGNMENT, &packAlignment);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels);
	glPixelStorei(GL_PACK_ALIGNMENT, packAlignment);

	for (i=0; i<h; i++)
		memcpy(((char *) temp->pixels) + temp->pitch * i, pixels + 3*w * (h-i-1), w*3);
	free(pixels);

	if (SDL_SaveBMP(temp, file) != 0)
		fprintf(stderr, "Could not save screenshot: %s\n", SDL_GetError());
	SDL_FreeSurface(temp);
	return;
}

bool GciAppVisible ()
{
  return screen && !(SDL_GetWindowFlags(screen) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN));
}

#endif // USE_SDL
