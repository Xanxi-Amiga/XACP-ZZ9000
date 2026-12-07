/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2005 Stuart Dalton (badcdev@gmail.com)

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#include "client.h"
#include "snd_codec.h"

static snd_codec_t *codecs;

/*
=================
S_CodecGetSound

Opens/loads a sound, tries codec based on the sound's file extension
then tries all supported codecs.
=================
*/
static void *S_CodecGetSound(const char *filename, snd_info_t *info)
{
	snd_codec_t *codec;
	snd_codec_t *orgCodec = NULL;
	qboolean	orgNameFailed = qfalse;
	char		localName[ MAX_QPATH ];
	const char	*ext;
	char		altName[ MAX_QPATH ];
	void		*rtn = NULL;

	Q_strncpyz(localName, filename, MAX_QPATH);

	ext = COM_GetExtension(localName);

	if( *ext )
	{
		// Look for the correct loader and use it
		for( codec = codecs; codec; codec = codec->next )
		{
			if( !Q_stricmp( ext, codec->ext ) )
			{
				// Load
				if( info )
					rtn = codec->load(localName, info);
				else
					rtn = codec->open(localName);
				break;
			}
		}

		// A loader was found
		if( codec )
		{
			if( !rtn )
			{
				// Loader failed, most likely because the file isn't there;
				// try again without the extension
				orgNameFailed = qtrue;
				orgCodec = codec;
				COM_StripExtension( filename, localName, MAX_QPATH );
			}
			else
			{
				// Something loaded
				return rtn;
			}
		}
	}

	// Try and find a suitable match using all
	// the sound codecs supported
	for( codec = codecs; codec; codec = codec->next )
	{
		if( codec == orgCodec )
			continue;

		Com_sprintf( altName, sizeof (altName), "%s.%s", localName, codec->ext );

		// Load
		if( info )
			rtn = codec->load(altName, info);
		else
			rtn = codec->open(altName);

		if( rtn )
		{
			if( orgNameFailed )
			{
				Com_DPrintf(S_COLOR_YELLOW "WARNING: %s not present, using %s instead\n",
						filename, altName );
			}

			return rtn;
		}
	}

	Com_Printf(S_COLOR_YELLOW "WARNING: Failed to %s sound %s!\n", info ? "load" : "open", filename);

	return NULL;
}

/*
=================
S_CodecInit
=================
*/
void S_CodecInit(void)
{
	codecs = NULL;

#ifdef USE_CODEC_OPUS
	S_CodecRegister(&opus_codec);
#endif

#ifdef USE_CODEC_VORBIS
	S_CodecRegister(&ogg_codec);
#endif

// Register wav codec last so that it is always tried first when a file extension was not found
	S_CodecRegister(&wav_codec);
}

/*
=================
S_CodecShutdown
=================
*/
void S_CodecShutdown(void)
{
	codecs = NULL;
}

/*
=================
S_CodecRegister
=================
*/
void S_CodecRegister(snd_codec_t *codec)
{
	codec->next = codecs;
	codecs = codec;
}

/*
=================
S_CodecLoad
=================
*/
void *S_CodecLoad(const char *filename, snd_info_t *info)
{
	return S_CodecGetSound(filename, info);
}

/*
=================
S_CodecOpenStream
=================
*/
/*
=================
XACP (ZZQuake3 B2): music tracks kept in ARM memory

B1d streamed the background track through the file RPC: every 64 KiB of
music stopped Core1 for the time of a 68k disk read and a Zorro copy, in
mid game.  A track is now read once, when it is opened, into newlib heap
memory (not the hunk: it survives the map changes), and played from there.
The introduction and the loop are both read when the track starts.  A small
least-recently-used set is kept; a track that cannot be held (no memory,
unknown size) is streamed as before.
=================
*/
#include "wire.h"
#include "port.h"

#define ZZ_MUSIC_TRACKS 8
/* B2b: music/sonic5.wav of q3dm1 is 17 284 224 bytes.  The B2a limit of
   12 MiB per track sent it back to disk streaming.  One track may now take
   the whole budget; the heap room test below is the real bound. */
#define ZZ_MUSIC_LIMIT (24*1024*1024)
#define ZZ_MUSIC_ONE   ZZ_MUSIC_LIMIT
#define ZZ_MUSIC_RESERVE (2u*1024u*1024u)   /* heap left free after a cached track */

typedef struct {
	char name[MAX_QPATH];
	snd_info_t info;
	byte *data;
	int size;
	int refs;
	unsigned used;
} zz_track_t;

static zz_track_t zz_tracks[ZZ_MUSIC_TRACKS];
static unsigned zz_music_clock, zz_music_misses;
static int zz_music_total;

static int zz_mem_read(snd_stream_t *stream, int bytes, void *buffer)
{
	zz_track_t *t = stream->ptr;
	int left = t->size - stream->pos;

	if (bytes > left) bytes = left;
	if (bytes <= 0) return 0;
	Com_Memcpy(buffer, t->data + stream->pos, bytes);
	stream->pos += bytes;
	return bytes;
}

static void zz_mem_close(snd_stream_t *stream)
{
	zz_track_t *t = stream->ptr;

	if (t->refs > 0) t->refs--;
	Z_Free(stream);
}

static snd_codec_t zz_mem_codec = { "", NULL, NULL, zz_mem_read, zz_mem_close, NULL };

static void zz_music_publish(void)
{
	int i, n = 0;

	for (i = 0; i < ZZ_MUSIC_TRACKS; i++) if (zz_tracks[i].data) n++;
	port_publish(MUSIC_BYTES, (unsigned)zz_music_total);
	port_publish(MUSIC_TRACKS, (unsigned)n);
	port_publish(MUSIC_MISSES, zz_music_misses);
}

static void zz_music_drop(zz_track_t *t)
{
	zz_music_total -= t->size;
	free(t->data);
	Com_Memset(t, 0, sizeof *t);
	zz_music_publish();
}

/* A slot for one more track of `size` bytes, or NULL.  The cache is bounded
   by ZZ_MUSIC_LIMIT and by the heap itself: a track is held only if
   ZZ_MUSIC_RESERVE bytes stay free after it.  Tracks not in use are dropped,
   oldest first, to make room. */
static zz_track_t *zz_music_room(int size)
{
	int i;

	for (;;) {
		zz_track_t *free_slot = NULL, *oldest = NULL;

		for (i = 0; i < ZZ_MUSIC_TRACKS; i++) {
			zz_track_t *t = &zz_tracks[i];
			if (!t->data) { if (!free_slot) free_slot = t; }
			else if (!t->refs && (!oldest || t->used < oldest->used)) oldest = t;
		}
		if (free_slot && zz_music_total + size <= ZZ_MUSIC_LIMIT
		    && zzq3_heap_room() >= (unsigned)size + ZZ_MUSIC_RESERVE) return free_slot;
		if (!oldest) return NULL;
		zz_music_drop(oldest);
	}
}

/* Called when another allocation of the engine fails (JIT code): every
   track not being played is given back.  The cache never outranks code. */
void zzq3_heap_pressure(void)
{
	int i, dropped = 0;

	for (i = 0; i < ZZ_MUSIC_TRACKS; i++)
		if (zz_tracks[i].data && !zz_tracks[i].refs) { zz_music_drop(&zz_tracks[i]); dropped++; }
	if (dropped) {
		zz_music_publish();
		Com_Printf("[B2 MUSIC] %d cached track(s) released under heap pressure\n", dropped);
	}
}

/* The track of this name, read if needed.  When the track cannot be held,
   *fallback receives the open file stream (or NULL when the file is absent). */
static zz_track_t *zz_music_get(const char *filename, snd_stream_t **fallback)
{
	snd_stream_t *real;
	zz_track_t *t;
	byte *data;
	int i, size, got = 0;

	*fallback = NULL;
	for (i = 0; i < ZZ_MUSIC_TRACKS; i++)
		if (zz_tracks[i].data && !Q_stricmp(zz_tracks[i].name, filename)) {
			zz_tracks[i].used = ++zz_music_clock;
			return &zz_tracks[i];
		}

	real = S_CodecGetSound(filename, NULL);
	if (!real) return NULL;
	size = real->info.size;
	if (size <= 0 || size > ZZ_MUSIC_ONE || strlen(filename) >= MAX_QPATH
	    || !(t = zz_music_room(size)) || !(data = malloc(size))) {
		zz_music_misses++;
		zz_music_publish();
		Com_Printf("[B2 MUSIC] %s streamed from disk: %d bytes, heap room %u\n", filename, size, zzq3_heap_room());
		*fallback = real;
		return NULL;
	}
	while (got < size) {
		int want = size - got, n;
		if (want > 65536) want = 65536;
		n = real->codec->read(real, want, data + got);
		if (n <= 0) break;
		got += n;
	}
	t->info = real->info;
	real->codec->close(real);
	if (got <= 0) {
		free(data);
		return NULL;
	}
	Q_strncpyz(t->name, filename, sizeof t->name);
	t->data = data;
	t->size = got;
	t->refs = 0;
	t->used = ++zz_music_clock;
	zz_music_total += got;
	zz_music_publish();
	Com_Printf("[B2 MUSIC] %s held in memory: %d bytes, heap room left %u\n", filename, got, zzq3_heap_room());
	return t;
}

void S_CodecPreload(const char *filename)
{
	snd_stream_t *fallback;

	if (port_option(OPTIONS2) & OPT2_NOMUSICCACHE) return;
	(void)zz_music_get(filename, &fallback);
	if (fallback) fallback->codec->close(fallback);
}

snd_stream_t *S_CodecOpenStream(const char *filename)
{
	snd_stream_t *stream, *fallback;
	zz_track_t *t;

	if (port_option(OPTIONS2) & OPT2_NOMUSICCACHE)
		return S_CodecGetSound(filename, NULL);
	t = zz_music_get(filename, &fallback);
	if (!t) return fallback;
	stream = Z_Malloc(sizeof(snd_stream_t));
	stream->codec = &zz_mem_codec;
	stream->file = 0;
	stream->info = t->info;
	stream->length = t->size;
	stream->pos = 0;
	stream->ptr = t;
	t->refs++;
	return stream;
}

void S_CodecCloseStream(snd_stream_t *stream)
{
	stream->codec->close(stream);
}

int S_CodecReadStream(snd_stream_t *stream, int bytes, void *buffer)
{
	return stream->codec->read(stream, bytes, buffer);
}

//=======================================================================
// Util functions (used by codecs)

/*
=================
S_CodecUtilOpen
=================
*/
snd_stream_t *S_CodecUtilOpen(const char *filename, snd_codec_t *codec)
{
	snd_stream_t *stream;
	fileHandle_t hnd;
	int length;

	// Try to open the file
	length = FS_FOpenFileRead(filename, &hnd, qtrue);
	if(!hnd)
	{
		Com_DPrintf("Can't read sound file %s\n", filename);
		return NULL;
	}

	// Allocate a stream
	stream = Z_Malloc(sizeof(snd_stream_t));
	if(!stream)
	{
		FS_FCloseFile(hnd);
		return NULL;
	}

	// Copy over, return
	stream->codec = codec;
	stream->file = hnd;
	stream->length = length;
	return stream;
}

/*
=================
S_CodecUtilClose
=================
*/
void S_CodecUtilClose(snd_stream_t **stream)
{
	FS_FCloseFile((*stream)->file);
	Z_Free(*stream);
	*stream = NULL;
}
