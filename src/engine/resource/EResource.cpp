#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"
#include "common/EString.h"

// The class is declared in game/level/EResource.h, where the generated trivial slots were
// first written (game/level/EResource.cpp). SafeDelete and the type accessors are in
// engine/manager/EResource.cpp, as on Wii; SafeDelete is the key function, so the vtable is
// emitted there and the destructor here can be linked by the rebuild.

EResource::EResource() : mRefCount(1)
{
    field_0x10_a = 0;
    field_0x10_b = 1;
    field_0x10_c = 0;
    mManager = 0;
    field_0x8 = 0;
    field_0xe = 0;
}

EResource::~EResource()
{
    if (mManager) {
        mManager->ResourceDestructing(this);
    }
}

// Wii: a resource writes "N/A" where a name would go.
void EResource::Write(EStream &stream)
{
    EString name("N/A");
    stream << name;
}

void EResource::Read(EStream &stream)
{
    EString name;
    if (!m_typeInfo.mNoName) {
        stream >> name;
    }
}

void EResource::Load(EFile &file)
{
    EString name;
    if (!m_typeInfo.mNoName) {
        file >> name;
    }
}

// Wii: an owned resource goes back through its manager; a free-standing one deletes itself
// when the count reaches zero.
void EResource::DelRef()
{
    if (mManager) {
        mManager->DelRef(this, 1);
    } else {
        mRefCount--;
        if (GetRefCount() == 0) {
            SafeDelete();
        }
    }
}

void EResource::AddRef()
{
    if (mManager)
        mManager->AddRef(this);
    else
        mRefCount++;
}
