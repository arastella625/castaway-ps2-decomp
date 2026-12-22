#ifndef GAME_LEVEL_ERLEVELSTREAM_H
#define GAME_LEVEL_ERLEVELSTREAM_H

class EFile;
class ERLevel;
class EStream;

// The level pointer's stream operators (Wii has the same three).
EStream &operator<<(EStream &stream, ERLevel *level);  // 0x195E00
EStream &operator>>(EStream &stream, ERLevel *&level); // 0x195E20
EFile &operator>>(EFile &file, ERLevel *&level);       // 0x195E60

#endif
