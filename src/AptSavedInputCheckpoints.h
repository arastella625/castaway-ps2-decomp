#ifndef APTSAVEDINPUTCHECKPOINTS_H
#define APTSAVEDINPUTCHECKPOINTS_H

#include "AptFile.h"
#include "AptFileSavedInputState.h"
#include "AptLoader.h"
#include "AptStringVector.h"

// Wii: AptSavedInputCheckpoints, which files the saved inputs wait for.
class AptSavedInputCheckpoints {
public:
    typedef AptStringVector<AptFileSavedInputState>::DbgIterator Iterator;

    AptStringVector<AptFileSavedInputState> mFiles; // 0x0

    ~AptSavedInputCheckpoints(); // 0x363C60

    // All inline on PS2; the names are the Wii's.
    // Moves a file from one state to another, or adds it in a third.
    void updateState(const EAStringC &name, AptFileSavedInputState::State from,
                     AptFileSavedInputState::State to, AptFileSavedInputState::State added)
    {
        for (Iterator it = mFiles.Begin(); it != mFiles.End(); ++it) {
            if (it->GetName() == name) {
                if (it->GetState() == from)
                    it->SetState(to);
                return;
            }
        }
        mFiles.PushBack(AptFileSavedInputState(name, added));
    }
    bool allStatesAre2(AptFileSavedInputState::State a, AptFileSavedInputState::State b)
    {
        for (Iterator it = mFiles.Begin(); it != mFiles.End(); ++it) {
            if (it->GetState() != a && it->GetState() != b)
                return false;
        }
        return true;
    }
    void Checkpoint(const EAStringC &name)
    {
        for (Iterator it = mFiles.Begin(); it != mFiles.End(); ++it) {
            if (it->GetName() == name) {
                if (it->GetState() == AptFileSavedInputState::kLoaded)
                    it->SetState(AptFileSavedInputState::kReached);
                return;
            }
        }
        if (gpLoader->IsLoaded(name))
            mFiles.PushBack(AptFileSavedInputState(name, AptFileSavedInputState::kReached));
        else
            mFiles.PushBack(AptFileSavedInputState(name, AptFileSavedInputState::kExpected));
    }
    void FileLoaded(const EAStringC &name)
    {
        updateState(name, AptFileSavedInputState::kExpected, AptFileSavedInputState::kReached,
                    AptFileSavedInputState::kLoaded);
    }
    bool CanLinkPendingFiles()
    {
        return allStatesAre2(AptFileSavedInputState::kReached, AptFileSavedInputState::kLoaded);
    }
    bool CanContinueSavedInputs()
    {
        return allStatesAre2(AptFileSavedInputState::kLinked, AptFileSavedInputState::kLoaded);
    }
    void AllLinked()
    {
        AptStringVector<AptFileSavedInputState> none;
        mFiles.Swap(none);
    }

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
};
extern AptSavedInputCheckpoints *gpSavedInputCheckpoints; // 0x529948

#endif
