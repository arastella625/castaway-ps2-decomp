#ifndef ENGINE_RESOURCE_ERMODEL_H
#define ENGINE_RESOURCE_ERMODEL_H

#pragma interface

#include "common/EBound3.h"
#include "game/level/EResource.h"
#include "engine/manager/EModelManager.h"

// Wii: ERModel, a resource. PS2 vtable 0x505AA8; its type-info object 0x5B9548 is named "ERModel" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERModel : public EResource {
public:
    u8 pad_0x14[0x54];  // 0x14  New allocates 0x148 bytes
    EBound3 mBounds;    // 0x68  CalcOrientedBoundBox turns it
    u8 pad_0x80[0x18];  // 0x80
    f32 mScale;         // 0x98  Wii +0x70: an animation controller's SetModelScaler gets it
    u8 pad_0x9c[0xac];  // 0x9c

    static ETypeInfo m_typeInfo; // 0x5B9548

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERModel();                          // 0x443070
    virtual void Refresh(EFile *file);           // 0x4539B0
    virtual void DelRefSubResources();           // 0x4539D0
    virtual void AddRefSubResources();           // 0x453A38
    virtual int TryIncrementSubResources();      // 0x453AA0

    bool HasModifiableColor();   // 0x454A28
    void CalcOrientedBoundSphere(const EMat4 &mat, struct EBoundSphere &sphere); // 0x453C50
    void Draw(class ERC *rc);    // 0x453E38
    void LoadModel(EFile *file); // 0x4435F8  Wii: LoadFromFile when the file is not null

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x44FFF0
    void *operator new(unsigned int size, void *place); // 0x450020
    ERModel();                                          // 0x442E28
    static EStorable *New();                            // 0x44FEE8
    static void Construct(ERModel *object);             // 0x44FF10
    static void Destruct(ERModel *object);              // 0x44FF38
};

#endif
