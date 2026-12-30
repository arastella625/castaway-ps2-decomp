#ifndef ENGINE_GRAPHICS_EWINDOW_H
#define ENGINE_GRAPHICS_EWINDOW_H

#pragma interface

#include "common/types.h"
#include "common/EVec3.h"
#include "common/TRect.h"

class ERC;
class ERenderSurface;

// Wii: EWindow, a view onto a render surface: the coordinates it maps from (input) and to
// (output), a clip rectangle and the matrix CalcWindowMat builds from them. The Wii object
// puts its vptr at 0 and the matrix at 8; every PS2 field sits 8 bytes lower, and the vptr
// follows the fields at 0x9C. Proven on PS2 by the constructor (0x3FE098), the destructor
// (0x40B620), SetRenderSurface (0x40B690) and ~CRDTarget (0x2985B8), which deletes one
// through slot 0. E3DWindow (vtable 0x501008, constructor 0x3EA0E0) derives from it.
class EWindow {
public:
    EMat4 mWindowMat;          // 0x00  Wii 0x08: CalcWindowMat
    TRect<f32> mInputCoords;   // 0x40  Wii 0x48: SetInputCoordinates
    TRect<f32> mOutputCoords;  // 0x50  Wii 0x58: SetOutputCoordinates
    TRect<f32> mClip;          // 0x60  Wii 0x68: SetClip; (0, 0, 1, 1) from the constructor
    TRect<f32> mCalcClip;      // 0x70  Wii 0x78: CalcClip's result
    TRect<f32> mScreenClip;    // 0x80  Wii 0x88: CalcClip
    ERenderSurface *mSurface;  // 0x90  Wii 0x98: SetRenderSurface; 0 for the screen
    int mSurfaceIndex;         // 0x94  Wii 0x9C: SetRenderSurface's second argument; 5 at first
    bool mVisible;             // 0x98  Wii 0xA0 (a byte there; a word store on PS2); true from the constructor; name ours
    // vptr                       0x9C

    // PS2 vtable 0x501050, Wii order.
    EWindow();                                                      // 0x3FE098
    virtual ~EWindow();                                             // 0x40B620
    virtual void Select(ERC *rc);                                   // 0x3FE168
    virtual void WindowMatrixChanged();                             // 0x402A18
    virtual void InputCoordinatesChanged();                         // 0x402A20
    virtual void OutputCoordinatesChanged();                        // 0x402A28
    virtual void SetRenderSurface(ERenderSurface *surface, int index); // 0x40B690
    virtual EWindow *Cast3DWindow();                                // 0x402A30

    void CalcWindowMat();                                        // 0x3FE540
    void CalcClip();                                             // 0x3FE680
    void SetClip(const TRect<f32> &rect);                        // 0x40B8D0
    void SetOutputCoordinates(const TRect<f32> &rect);           // 0x40B918
    static void ScaleForScreenshot(bool enable, int scaleX, int scaleY, int offsetX, int offsetY); // 0x40B730
    static void ScaleOutputRectForScreenshot(TRect<f32> *rect);  // 0x40B838

    // Wii: windows allocate from the main heap (__dl__7EWindow). Defined inline in
    // EWindow.cpp, so users of this header need no heap declarations.
    void operator delete(void *block);
    // As inline as the one above, in the files that make one (CRDTarget.cpp).
    void *operator new(unsigned int size);

    static EWindow *m_pCurrentWindow;   // 0x49FE38
    static EWindow *m_pCurrent3DWindow; // 0x49FE3C
    // Wii: a screenshot renders the screen in tiles; each window's output is scaled by
    // m_globalScale and moved back by m_globalOffset (ScaleForScreenshot sets both).
    static EVec3 m_globalScale;         // 0x581DD0
    static EVec3 m_globalOffset;        // 0x581DE0
};

#endif
