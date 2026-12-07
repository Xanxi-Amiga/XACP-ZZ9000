/* SPDX-License-Identifier: GPL-2.0-or-later
 * ZZQuake3 B3: background music handed to the 68k side.
 *
 * As in the ZZQuake launchers, the music does not go through Core1: the
 * launcher plays an MP3 file that Core0 decodes (XACP stream service of the
 * firmware).  The engine only says which track starts, stops, and at what
 * volume.  Nothing here runs per sample or per frame except one comparison.
 */
#include <string.h>
#include "wire.h"
#include "port.h"

static int host_playing;
static int last_volume = -1;

/*  1  the host plays the track: the engine opens no stream
 *  0  the engine plays it (mode ENGINE, or MP3_OR_WAV without an MP3 file)
 * -1  no music for this track (mode MP3, no MP3 file)
 * -2  music is off (MUSIC=NONE): nothing is asked, nothing is said */
int zzq3_music_start(const char *intro, const char *loop)
{
    unsigned mode = port_option(MUSIC_MODE);
    char names[2u * MUSIC_NAME_MAX];
    size_t a, b;

    if (mode == MUSIC_MODE_ENGINE) return 0;
    if (mode == MUSIC_MODE_OFF) { host_playing = 0; return -2; }
    if (!intro) intro = "";
    if (!loop || !*loop) loop = intro;
    a = strlen(intro); b = strlen(loop);
    host_playing = 0;
    last_volume = -1;
    if (a && a < MUSIC_NAME_MAX && b < MUSIC_NAME_MAX) {
        memcpy(names, intro, a + 1u);
        memcpy(names + a + 1u, loop, b + 1u);
        host_playing = port_music(OP_MUSIC_PLAY, names, (unsigned)(a + b + 2u)) == 1;
    } else {
        (void)port_music(OP_MUSIC_STOP, NULL, 0);      /* whatever was playing ends */
    }
    if (host_playing) return 1;
    return mode == MUSIC_MODE_MP3_OR_WAV ? 0 : -1;
}

void zzq3_music_stop(void)
{
    if (!host_playing) return;
    host_playing = 0;
    (void)port_music(OP_MUSIC_STOP, NULL, 0);
}

/* s_musicvolume, 0..1: sent when it changes, never per frame. */
void zzq3_music_volume(float volume)
{
    int v;

    if (!host_playing) return;
    v = (int)(volume * 256.0f + 0.5f);
    if (v < 0) v = 0;
    if (v > 256) v = 256;
    if (v == last_volume) return;
    last_volume = v;
    (void)port_music(OP_MUSIC_VOLUME, NULL, (unsigned)v);
}
