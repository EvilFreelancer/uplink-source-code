/*
	Sound garden sound library
	SDL_mixer support
  */

// Now used instead of soundgarden_win32
//#ifndef WIN32
#ifdef USE_SDL

#include <stdio.h>
//#include <stdarg.h>

#ifndef WIN32
#include <unistd.h>
#endif // WIN32

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>
#include <SDL_mixer.h>
#include <mikmod.h>
#include <atomic>

#include "tosser.h"
#include "soundgarden.h"

#include "mmgr.h"

static MODULE *currentmod = NULL;
static bool musicReady = false;
static std::atomic<bool> musicFinished(false);
static std::atomic<int> musicVolume(85);
static BTree <Mix_Chunk *> cache;					// Stores sounds already loaded

static void SgPrintActualSoundSettings();
static void SgPrintSDLMixerVersionInfo();
static void SgSetProcessPriority();

static const int sampleRate = 22050;

static bool SgInitialised = false;

//#define _DEBUG

#ifdef _DEBUG
#define SgDebugPrintf(format,...) printf(format,__VA_ARGS__)
#else
#define SgDebugPrintf(format,...)
#endif

/*
static void SgDebugPrintf( const char *fmt, ... )
{
#ifdef _DEBUG
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt,ap);
    va_end(ap);
#endif
}
*/

void SgInitialise ()
{
  /* Initialise the SoundGarden library */

  if (SgInitialised) return;
  SDL_SetMainReady();
  SgPrintSDLMixerVersionInfo();

#ifdef _DEBUG
  if (SDL_Init(SDL_INIT_AUDIO|SDL_INIT_NOPARACHUTE) == -1) {
#else
  if (SDL_Init(SDL_INIT_AUDIO) == -1) {
#endif
    printf("SDL_Init error: %s\n", SDL_GetError());
    return;
  }

  int fragmentSize = 512;

  //if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, fragmentSize)==-1) {
  if (Mix_OpenAudioDevice(sampleRate, AUDIO_S16SYS, 2, fragmentSize, NULL, 0)==-1) {
    printf("Mix_OpenAudio error: %s\n", Mix_GetError());
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return;
  }

  /* Allocate an appropriate number of mixing channels */
  Mix_AllocateChannels(16);
  
  /* Reserve the first channel for music effects */
  Mix_ReserveChannels(1);

  // Uplink ships MikMod UNI files, unsupported by SDL_mixer builds using XMP.
  MikMod_RegisterDriver(&drv_nos);
  MikMod_RegisterAllLoaders();
  md_mixfreq = sampleRate;
  md_mode = DMODE_16BITS | DMODE_STEREO | DMODE_SOFT_MUSIC | DMODE_INTERP;
  musicReady = MikMod_Init(NULL) == 0;
  if (!musicReady) printf("MikMod initialization failed: %s\n", MikMod_strerror(MikMod_errno));
  SgInitialised = true;
  SgPrintActualSoundSettings();  
  
  SgSetProcessPriority();
};

static void SgSetProcessPriority()
{
}

static void SgPrintSDLMixerVersionInfo()
{
  SDL_version compile_version;
  const SDL_version *link_version;

  MIX_VERSION(&compile_version);
  printf("Compiled with SDL_mixer version: %d.%d.%d\n", 
	 compile_version.major,
	 compile_version.minor,
	 compile_version.patch);
  link_version=Mix_Linked_Version();
  printf("Running with SDL_mixer version: %d.%d.%d\n", 
	 link_version->major,
	 link_version->minor,
	 link_version->patch);
}

static void SgPrintActualSoundSettings()
{
  if (!SgInitialised)
    return;

  // get and print the audio format in use
  int numtimesopened, frequency, channels;
  Uint16 format;
  numtimesopened=Mix_QuerySpec(&frequency, &format, &channels);
  if(!numtimesopened) {
    SgDebugPrintf("Mix_QuerySpec: %s\n",Mix_GetError());
  }
  else {
    const char *format_str="Unknown";
    switch(format) {
    case AUDIO_U8: format_str="U8"; break;
    case AUDIO_S8: format_str="S8"; break;
    case AUDIO_U16LSB: format_str="U16LSB"; break;
    case AUDIO_S16LSB: format_str="S16LSB"; break;
    case AUDIO_U16MSB: format_str="U16MSB"; break;
    case AUDIO_S16MSB: format_str="S16MSB"; break;
    }
    printf("SDL_Mixer audio configuration: opened %d times, %dHz (%s) %d channels\n", 
	   numtimesopened, frequency, format_str, channels);
  }
}


void SgShutdown()
{
  if (!SgInitialised)
    return;

  SgStopMod();
  if (musicReady) MikMod_Exit();
  musicReady = false;

  Mix_HaltChannel(-1); /* Stop playback on all channels */
  Mix_CloseAudio();
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
  SgInitialised = false;
}

void SgPlaySound ( char *fullfilename, char *id, bool synchronised )
{
  if (!SgInitialised)
    return;

  Mix_Chunk *sample = NULL;
  char *sampleid = id ? id : fullfilename;

  if ( cache.LookupTree ( sampleid ) ) {

    // Sound sample already loaded into memory - start it playing
		
    sample = cache.GetData ( sampleid );
		
    if ( !sample ) {

      SgDebugPrintf ( "SoundGarden WARNING : Failed to load sound file from cache : %s\n", fullfilename );
      cache.RemoveData ( sampleid );
      return;

    }

  }
  else {

    // Load sample and place into cache

    sample = Mix_LoadWAV( fullfilename );
    if ( !sample ) {
      SgDebugPrintf ( "SoundGarden WARNING : Failed to load sound file %s\n (%s)", fullfilename, Mix_GetError() );
      return;
    }

    cache.PutData ( sampleid, sample );

  }

  Mix_VolumeChunk(sample, MIX_MAX_VOLUME / 4 );
  if ( Mix_PlayChannel(-1 /* First free unreserved channel */, sample, 0 /* number of loops */) == -1 ) {
    SgDebugPrintf("SoundGarden WARNING : Failed to play sound file %s\n (%s)\n", 
      fullfilename, Mix_GetError());
  }
}

// Only the audio thread touches MikMod while the hook is installed.
static void SDLCALL mixModule(void *, Uint8 *stream, int length)
{
  md_musicvolume = musicVolume.load();
  VC_WriteBytes(reinterpret_cast<SBYTE *>(stream), length);
  if (!Player_Active()) musicFinished.store(true);
}

void SgPlayMod ( char *fullfilename )
{
  if (!musicReady) return;
  SgStopMod();
  currentmod = fullfilename ? Player_Load(fullfilename, 64, 0) : NULL;
  if (!currentmod) {
    printf("Cannot load music %s: %s\n", fullfilename ? fullfilename : "(missing)",
           MikMod_strerror(MikMod_errno));
    musicFinished.store(true);
    return;
  }
  currentmod->wrap = 1;
  Player_Start(currentmod);
  Mix_HookMusic(mixModule, NULL);
}

void SgSetModVolume ( int newvolume )
{
  musicVolume.store(SDL_clamp(newvolume * 85 / 20, 0, 128));
}

void SgStopMod ()
{
  if (currentmod) {
    Mix_HookMusic(NULL, NULL);
    Player_Stop();
    Player_Free(currentmod);
    currentmod = NULL;
  }
  musicFinished.store(false);
}

bool SgModFinished ()
{
  return musicFinished.load();
}

#endif
