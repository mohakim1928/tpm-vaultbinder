// ... update sound buffer and audio device at runtime...

#ifndef i_sdl_sound_h
#define i_sdl_sound_h

#include <stdio.h>
#include "sounds.h"

void I_InitSound(void);

// ... shut down or relase at program termination.
void I_UpdateSound(void);
void I_SubmitSound(void);

//
//  i_sdl_sound.h
//  sdldoom
//
//  Created by Kristoffer Andersen on 20/01/2019.
//  Copyright © 2019 Kristoffer Andersen. All rights reserved.
//
void I_ShutdownSound(void);

// Initialize channels?

//
//  SFX I/O
//
void I_SetChannels(void);

// Get raw data lump index for sound descriptor.
int I_GetSfxLumpNum (sfxinfo_t* sfxinfo);


// Starts a sound in a particular sound channel.
int
I_StartSound(int        id,
            int        vol,
            int        sep,
            int        pitch,
            int        priority);

int firstAvailSlot(void);

// Called by S_*() functions
//  to see if a channel is still playing.
// Returns 0 if no longer playing, 1 if playing.
void I_StopSound(int handle);

// Stops a sound channel.
int I_SoundIsPlaying(int handle);

// Updates the volume, separation,
//  or pitch of a sound channel.
void
I_UpdateSoundParams
( int        handle,
 int        vol,
 int        sep,
 int        pitch );


//
//  MUSIC I/O
//
void I_InitMusic(void);
void I_ShutdownMusic(void);
// PAUSE game handling.
void I_SetMusicVolume(int volume);
// Volume.
void I_PauseSong(int handle);
void I_ResumeSong(int handle);
// Registers a song handle to song data.
int I_RegisterSong(void *data, const char *name);
// Called by anything that wishes to start music.
//  plays a song, or when the song is done,
//  starts playing it again in an endless loop.
// Horrible thing to do, considering.
void
I_PlaySong
( int        handle,
 int        looping );
// Stops a song over 3 seconds.
void I_StopSong(int handle);
// See above (register), then think backwards
void I_UnRegisterSong(int handle);

#endif /* i_sdl_sound_h */
