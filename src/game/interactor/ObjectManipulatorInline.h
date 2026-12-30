#ifndef GAME_INTERACTOR_OBJECTMANIPULATORINLINE_H
#define GAME_INTERACTOR_OBJECTMANIPULATORINLINE_H

#include "game/interactor/ObjectManipulator.h"

// Wii keeps this constructor; PS2 has it only inside the three tools'. Each tool's is in its own
// file, because each has its own copy of the float.
inline InteractorModule::ObjectManipulator::ObjectManipulator()
    : mOverlapPos(0.0f),
      mOverlapDistSq(3.4e38f),
      mTrackOverlap(1),
      mGrabOffset(0.0f),
      field_0x1d0(1),
      mReturning(0),
      mReturnFrames(0),
      mLastTile(-1, -1),
      field_0x1e8(0),
      mMoved(1)
{
    m_UndoRedoCommand.EraseInline();
}

#endif
