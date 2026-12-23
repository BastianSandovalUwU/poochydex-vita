#include "built_in_song.h"

// They are in data/music.S.
extern "C" const char embedded_music[];
extern "C" const char embedded_music_end[];

namespace audio {

std::string builtInSong()
{
   return std::string(embedded_music, embedded_music_end);
}

} // namespace audio
