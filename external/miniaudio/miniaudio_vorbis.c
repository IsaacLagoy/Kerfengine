// miniaudio only decodes Ogg Vorbis when the stb_vorbis declarations come first
#define STB_VORBIS_HEADER_ONLY
#include "../stb_vorbis.c"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

// stb_vorbis implementation goes after miniaudio as its docs require
#undef STB_VORBIS_HEADER_ONLY
#include "../stb_vorbis.c"
