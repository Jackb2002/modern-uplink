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

#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL.h>

#ifdef SG_MIKMOD
// SDL2_mixer builds that only use libxmp for tracker music can't read
// Uplink's MikMod .uni modules, so when SDL_mixer refuses a module we play
// it with libmikmod directly and feed its output through Mix_HookMusic.
#include <mikmod.h>
#endif

#include "tosser.h"
#include "soundgarden.h"

#include "mmgr.h"

static Mix_Music *currentmod = NULL;
static BTree <Mix_Chunk *> cache;					// Stores sounds already loaded

//static pthread_t mikmod_update_thread;
//static bool sg_thread_termination_requested = false;

//static void SgDebugPrintf( const char *fmt, ... );
static void * SgUpdateMikModThread( void *arg );

static void SgPrintActualSoundSettings();
static void SgPrintSDLMixerVersionInfo();
static void SgSetProcessPriority();

static int playerVolume = SDL_MIX_MAXVOLUME / 2;

static bool SgInitialised = false;

static int musicVol();

#ifdef SG_MIKMOD

static MODULE *mikmodModule = NULL;
static bool mikmodInitialised = false;
static bool mikmodUnavailable = false;

static void SgMikModMix ( void *udata, Uint8 *stream, int len )
{
  if ( mikmodModule && Player_Active () )
    VC_WriteBytes ( (SBYTE *) stream, (ULONG) len );
}

static bool SgMikModInit ()
{
  if ( mikmodInitialised ) return true;
  if ( mikmodUnavailable ) return false;

  int frequency = 0, channels = 0;
  Uint16 format = 0;
  if ( !Mix_QuerySpec ( &frequency, &format, &channels ) ||
       format != AUDIO_S16SYS || channels < 1 || channels > 2 ) {
    printf ( "SoundGarden: MikMod fallback disabled, unsupported audio format\n" );
    mikmodUnavailable = true;
    return false;
  }

  MikMod_RegisterDriver ( &drv_nos );
  MikMod_RegisterAllLoaders ();

  md_mixfreq = (UWORD) frequency;
  md_mode = DMODE_16BITS | DMODE_SOFT_MUSIC | DMODE_SOFT_SNDFX | DMODE_INTERP;
  if ( channels == 2 ) md_mode |= DMODE_STEREO;
  md_device = 0;

  if ( MikMod_Init ( (CHAR *) "" ) ) {
    printf ( "SoundGarden: MikMod_Init failed: %s\n", MikMod_strerror ( MikMod_errno ) );
    mikmodUnavailable = true;
    return false;
  }

  printf ( "SoundGarden: using libmikmod %ld.%ld.%ld for tracker music\n",
           ( MikMod_GetVersion () >> 16 ) & 255, ( MikMod_GetVersion () >> 8 ) & 255, MikMod_GetVersion () & 255 );
  mikmodInitialised = true;
  return true;
}

static bool SgMikModPlay ( char *fullfilename )
{
  if ( !SgMikModInit () ) return false;

  mikmodModule = Player_Load ( (CHAR *) fullfilename, 64, 0 );
  if ( !mikmodModule ) {
    printf ( "SoundGarden WARNING : MikMod failed to load %s (%s)\n", fullfilename, MikMod_strerror ( MikMod_errno ) );
    return false;
  }

  mikmodModule->wrap = 1;   // loop forever, like Mix_PlayMusic ( ..., -1 )
  mikmodModule->loop = 1;
  Player_Start ( mikmodModule );
  Player_SetVolume ( (SWORD) musicVol () );
  Mix_HookMusic ( SgMikModMix, NULL );
  return true;
}

static void SgMikModStop ()
{
  if ( !mikmodModule ) return;
  Mix_HookMusic ( NULL, NULL );   // takes the audio lock, so the callback is no longer running
  Player_Stop ();
  Player_Free ( mikmodModule );
  mikmodModule = NULL;
}

#endif // SG_MIKMOD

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
  if (Mix_OpenAudio(22050, MIX_DEFAULT_FORMAT, 2, fragmentSize)==-1) {
    printf("Mix_OpenAudio error: %s\n", Mix_GetError());
    return;
  }

  /* Allocate an appropriate number of mixing channels */
  Mix_AllocateChannels(16);
  
  /* Reserve the first channel for music effects */
  Mix_ReserveChannels(1);

  SgPrintActualSoundSettings();  
  
  SgSetProcessPriority();

  SgInitialised = true;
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
    char *format_str="Unknown";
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

#ifdef SG_MIKMOD
  if ( mikmodInitialised ) {
    MikMod_Exit ();
    mikmodInitialised = false;
  }
#endif

  Mix_HaltChannel(-1); /* Stop playback on all channels */
  Mix_CloseAudio();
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

static int musicVol()
{
	//return (int) ( playerVolume / 20.0 * ( MIX_MAX_VOLUME / 4.0 ) );
	return (int) ( playerVolume / 20.0 * ( MIX_MAX_VOLUME / 1.5 ) );
}

void SgPlayMod ( char *fullfilename )
{

  if (!SgInitialised)
    return;

  SgStopMod ();

  currentmod=Mix_LoadMUS(fullfilename);

  /* didn't work -> exit with errormsg. */

  if(currentmod==NULL){
#ifdef SG_MIKMOD
    if ( SgMikModPlay ( fullfilename ) ) {
      SgDebugPrintf ( "SoundGarden Playing Music with MikMod : %s\n", fullfilename );
      return;
    }
#endif
    SgDebugPrintf("SoundGarden WARNING : Failed to load music file %s\n (%s)\n", 
      fullfilename, Mix_GetError());
    return;
  }

  /*  start playing the module: */
        
  Mix_VolumeMusic(musicVol());
	
  //Mix_PlayMusic(currentmod, 0 /* loops */);
  if ( Mix_PlayMusic(currentmod, -1 /* loops */) == -1 ) {
    SgDebugPrintf("SoundGarden WARNING : Failed to play music file %s\n (%s)\n", 
      fullfilename, Mix_GetError());
    return;
  }
        
  SgDebugPrintf ( "SoundGarden Playing Music : %s\n", fullfilename );

}

void SgSetModVolume ( int newvolume )
{
  if (!SgInitialised)
    return;

  SgDebugPrintf ( "SoundGarden Music Volume: %d\n", newvolume );
    
  playerVolume = newvolume;
  Mix_VolumeMusic( musicVol() );
#ifdef SG_MIKMOD
  if ( mikmodModule ) Player_SetVolume ( (SWORD) musicVol () );
#endif
}

void SgStopMod ()
{
  if (!SgInitialised)
    return;

  if (currentmod) {
    Mix_HaltMusic();
    Mix_FreeMusic(currentmod);  /* and free the module */
    currentmod = NULL;
  }

#ifdef SG_MIKMOD
  SgMikModStop ();
#endif
}

bool SgModFinished ()
{
  if (!SgInitialised)
    return false;

#ifdef SG_MIKMOD
  if ( mikmodModule ) return !Player_Active ();
#endif

  return !currentmod || !Mix_PlayingMusic ();
}

#endif
//#endif

