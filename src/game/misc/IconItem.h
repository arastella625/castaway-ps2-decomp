#ifndef GAME_MISC_ICONITEM_H
#define GAME_MISC_ICONITEM_H

#include "common/types.h"
#include "common/EVec3.h"
#include "common/EVec4.h"
#include "game/misc/PaneItem.h"

class ERShader;

// Wii: DrawIcon(ERC *, EVec2 &pos, EVec2 &size, EVec4 &color, ERShader *).
void DrawIcon(ERC *rc, EVec2 &pos, EVec2 &size, EVec4 &color, ERShader *shader); // 0x199510

// Wii: IconItem, a pane item that draws one shader as an icon. Fields from the Wii
// constructor (item type 3), at the same offsets. PS2 vtable 0x4B42C0; the destructor
// (0x19C418) is PaneItem's body only, so it stores PaneItem's vtable.
class IconItem : public PaneItem {
public:
    IconItem(); // Wii: PaneItem(3)

    EVec3 mColor;       // 0x20
    f32 mAlpha;         // 0x2C
    ERShader *mShader;  // 0x30  a resource: ReleaseShader drops its reference

    virtual void Startup();
    virtual void Shutdown();
    virtual void Draw(ERC *rc, f32 alpha);
    virtual void SetColor(EVec4 &color);
    virtual EVec4 GetColor();

    void ReleaseShader();
};

#endif
