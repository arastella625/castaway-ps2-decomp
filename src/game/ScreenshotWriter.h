#ifndef GAME_SCREENSHOTWRITER_H
#define GAME_SCREENSHOTWRITER_H

#include "common/types.h"

// PS2 only: it writes a screenshot drawn in tiles to one TGA file, a row of tiles at a time.
// Names ours. The object may well be more than that, the PS2's own EGraphics: it holds the shadow
// texture too, and where the Wii prepares that one it calls _ngcGfx.
class ScreenshotWriter {
public:
    u8 pad_0x0[0x2dc];
    class ERenderSurface *mShadowSurface; // 0x2dc  what ERLevel::DrawShadowMask draws into

    void Open(const char *name, int tilesX, int tilesY);                           // 0x41B378
    void GrabTile(int a, int tileX, int b, int tilesX, int c, int d);              // 0x41B530
    void WriteRow(int tilesX, int tilesY);                                         // 0x433FD0
    void Close();                                                                  // 0x434018
    void DrawFog(class ERC *erc); // 0x4340E0  after the level, where the ERC has a fog. Name ours
};
extern ScreenshotWriter gScreenshotWriter; // 0x594FD0

#endif
