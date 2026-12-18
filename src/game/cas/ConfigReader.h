#ifndef GAME_CAS_CONFIGREADER_H
#define GAME_CAS_CONFIGREADER_H

// Wii: ConfigReader, which reads the Create-a-Sim icon settings from a text file. Only what the
// decompiled code uses is declared.
class ConfigReader {
public:
    const char *GetValue(int section, int item);                        // 0x461F68
    bool GetStringValue(int section, int item, const char *&value);     // 0x142F38
};

#endif
