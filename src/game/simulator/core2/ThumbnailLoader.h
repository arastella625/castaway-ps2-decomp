#ifndef GAME_SIMULATOR_CORE2_THUMBNAILLOADER_H
#define GAME_SIMULATOR_CORE2_THUMBNAILLOADER_H

class ObjSelector;
class ReconBuffer;

// Wii: ThumbnailLoader, which streams the picture of a selector's character.
class ThumbnailLoader {
public:
    ObjSelector *mSelector; // 0x00  name ours

    ThumbnailLoader(ObjSelector *selector) : mSelector(selector) {}
    void DoStream(ReconBuffer *buffer, int version); // 0x19F188
};

#endif
