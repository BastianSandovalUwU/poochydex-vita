// Includes the audio decoders with the same options everywhere. Only decoders.c compiles them.
#pragma once

#define DR_MP3_NO_STDIO
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_COMMENTS

#ifndef COMPILE_DECODERS
#define STB_VORBIS_HEADER_ONLY
#endif

#include "dr_mp3.h"
// It goes last because it leaves macros with names of one letter.
#include "stb_vorbis.c"
