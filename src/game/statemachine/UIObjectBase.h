#ifndef GAME_STATEMACHINE_UIOBJECTBASE_H
#define GAME_STATEMACHINE_UIOBJECTBASE_H

#pragma interface

#include "common/StringFunctions.h"
#include "common/types.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UITables.h"

class ERC;
class ERShader;

// Wii: UIObjectBase, the base of the UI wrappers the states own (Wrapper, the HUD targets).
// No base class, so the vptr is last: 0x84 on PS2, and the object is 0x88 bytes. Every state
// that frees one calls slot 1 through +0x84 with 3, a virtual delete. PS2 vtable 0x4BF770.
//
// The fields are the Wii constructor's and UIObjectBaseClean's. Up to +0x28 a PS2 offset is
// the Wii's less 4 (Wii's vptr is first); the five functors are 0x10 bytes here and 0x14 on
// Wii, so from +0x78 it is the Wii's less 0x18; and PS2 has no EVec2 (Wii +0x98). CURTarget's
// constructor (0x278BF0) zeroes the same words, and the targets' destructors pass +0x80 to
// CURTarget::AddVisibilityRef (G2DTarget::UnloadUI, PPCTarget). Names ours where the Wii
// gives no call to name them by.
class UIObjectBase {
public:
    // Wii's names: the part of the screen that text keeps to, from 0 to 1.
    static const f32 SAFE_LEFT;   // 0x4BF96C
    static const f32 SAFE_TOP;    // 0x4BF970
    static const f32 SAFE_RIGHT;  // 0x4BF974
    static const f32 SAFE_BOTTOM; // 0x4BF978

    int mEnabled;                              // 0x00  Wii +4, a byte; Clean does nothing while 0
    GetVariableCommandTable *mGetVariableTable;       // 0x04  Wii +8
    SetVariableCommandTable *mSetVariableTable;       // 0x08  Wii +0xC
    GetLocalizableCommandTable *mGetLocalizableTable; // 0x0c  Wii +0x10
    UIUpdateTable *mUpdateTable;               // 0x10  Wii +0x14
    UIDrawTable *mDrawTable;                   // 0x14  Wii +0x18
    UIUserDrawCBTable *mUserDrawTable;         // 0x18  Wii +0x1C
    UI2D *m2D;                                 // 0x1c  Wii +0x20
    UI3D *m3D;                                 // 0x20  Wii +0x24
    UIAUDIO *mAudio;                           // 0x24  Wii +0x28
    CBFunctor1wRet<const char *, char *> mGetVariableFunctor;     // 0x28  Wii +0x2C
    CBFunctor2<const char *, const char *> mSetVariableFunctor;   // 0x38  Wii +0x40
    CBFunctor1wRet<const char *, u16 *> mGetLocalizableFunctor;   // 0x48  Wii +0x54
    CBFunctor0 mUpdateFunctor;                 // 0x58  Wii +0x68
    CBFunctor1<ERC *> mDrawFunctor;            // 0x68  Wii +0x7C
    UIUserDrawCBTable::Functor *mUserDrawFunctor; // 0x78  Wii +0x90, the user-draw table owns it. Name ours.
    const char *mBankName;                     // 0x7c  Wii +0x94, passed to the singletons
    int mCursorRef;                            // 0x80  Wii +0xA0, a CURTarget visibility reference
    // vptr                                       0x84

    // Wii: the constructor, which only clears the fields. PS2 inlines it into every target's
    // (HUDTarget's), as it does UIObjectBaseInit.
    UIObjectBase()
        : mEnabled(0), mGetVariableTable(0), mSetVariableTable(0), mGetLocalizableTable(0),
          mUpdateTable(0), mDrawTable(0), mUserDrawTable(0),
          mGetVariableFunctor((CBFunctorBase::DummyInit *)0),
          mSetVariableFunctor((CBFunctorBase::DummyInit *)0),
          mGetLocalizableFunctor((CBFunctorBase::DummyInit *)0),
          mUpdateFunctor((CBFunctorBase::DummyInit *)0), mDrawFunctor((CBFunctorBase::DummyInit *)0),
          mUserDrawFunctor(0), mCursorRef(0)
    {
    }

    // Inline: Wrapper's destructor (0x2717F0) ends with this vtable store. The out-of-line
    // copy is 0x2721A8.
    virtual ~UIObjectBase();
    virtual void SetVariable(const char *a, const char *b);
    virtual int GetVariable(const char *a);
    virtual int GetLocalizable(const char *a);
    virtual void Update();
    virtual void Draw(ERC *a);

    // Static helpers, in game/ui/core/UIObjectBase.cpp (Wii keeps them in ui/core). The
    // filter ids are AptViewer's; a command is an ECTRL_CMD, an int here so this header
    // needs no include.
    static void popAptButtonFilter(u32 id);                         // 0x279AB8
    static void removeCmdFromAptButtonFilter(u32 id, int cmd);      // 0x279AE8
    static u32 pushAptButtonFilterALL(const char *name);            // 0x279B18
    static int makeNumberString(int number, u16 *out);              // 0x279B98
    static int makeMoneyString(int amount, u16 *out, bool a);       // 0x279C18
    static int makePetPointString(int amount, u16 *out, bool a);    // 0x279C98
    static void doUIQDStringSubstitution(u16 *text);                // 0x279D18
    static void AptViewer_CallFunction(const char *a, char *b, const char *c, int d,
                                       const char *const *e);       // 0x279D38
    static u32 get_blank_shader_id();                               // 0x279D80
    static int play_error_sound();                                  // 0x279D90

    // Wii keeps these as functions; PS2 inlines them (the PlazaStore constructors,
    // MODTarget::SetWarning, NV5Target::EnterToolMode). The return types are the Wii's.
    int Install2DObject(const char *name, u32 shader, int a)
    {
        if (mEnabled && m2D)
            return m2D->InstallEntry(name, shader, mBankName, a);
        return 0;
    }
    // Wii: the overload taking a shader (CASGridTarget::SetVariable).
    int Install2DObject(const char *name, ERShader *shader, int a)
    {
        if (mEnabled && m2D)
            return m2D->InstallEntry(name, shader, mBankName, a);
        return 0;
    }
    // PCTTarget::on_selection_changed
    int UnInstall2DObject(const char *name)
    {
        if (mEnabled && m2D)
            return m2D->UnInstallEntry(name);
        return 0;
    }
    int InstallAudio(const char *name, u32 sound)
    {
        if (mEnabled && mAudio)
            return mAudio->InstallEntry(name, sound, mBankName);
        return 0;
    }
    int UnInstallAudio(const char *name)
    {
        if (mEnabled && mAudio)
            return mAudio->UnInstallEntry(name);
        return 0;
    }
    // PCTTarget::update_object_shader
    int Install3DObject(const char *name, u32 a, u32 b, u32 c, int d)
    {
        if (mEnabled && m3D)
            return m3D->AddEntry(name, a, b, c, mBankName, d);
        return 0;
    }
    // Wii keeps it as a weak function too; PS2 inlines it (RMDTarget::~RMDTarget).
    int UnInstall3DObject(const char *name)
    {
        if (mEnabled && m3D)
            return m3D->UnInstallEntry(name);
        return 0;
    }

    // Wii's name.
    void UIObjectBaseInit()
    {
        mGetVariableTable = GetVariableCommandTable::Instance();
        mSetVariableTable = SetVariableCommandTable::Instance();
        mGetLocalizableTable = GetLocalizableCommandTable::Instance();
        mUpdateTable = UIUpdateTable::Instance();
        mDrawTable = UIDrawTable::Instance();
        mUserDrawTable = UIUserDrawCBTable::Instance();
        m2D = UI2D::Instance();
        m3D = UI3D::Instance();
        mAudio = UIAUDIO::Instance();
        mEnabled = 1;
    }
    // Wii's names.
    int InstallUpdate(UIUpdateTable::UpdateTablePriority priority)
    {
        if (mEnabled && mUpdateFunctor)
            return mUpdateTable->InstallEntry(priority, mUpdateFunctor, mBankName);
        return 0;
    }
    int InstallDraw(UIDrawTable::DrawTablePriority priority)
    {
        if (mEnabled && mDrawFunctor)
            return mDrawTable->InstallEntry(priority, mDrawFunctor, mBankName);
        return 0;
    }

    // Wii's names. The movie's variable goes to this target's functions.
    int InstallGetVariableCommand(const char *name)
    {
        if (mEnabled)
            return mGetVariableTable->InstallCommand(name, mGetVariableFunctor);
        return 0;
    }
    int InstallSetVariableCommand(const char *name)
    {
        if (mEnabled)
            return mSetVariableTable->InstallCommand(name, mSetVariableFunctor);
        return 0;
    }
    // Wii's name; H2DTarget::Update.
    int UnInstallSetVariableCommand(const char *name)
    {
        if (mEnabled)
            return mSetVariableTable->UnInstallCommand(name);
        return 0;
    }
    int InstallGetLocalizableCommand(const char *name)
    {
        if (mEnabled)
            return mGetLocalizableTable->InstallCommand(name, mGetLocalizableFunctor);
        return 0;
    }

    // Wii: UIObjectBaseClean (ui/core), which every target's destructor calls first thing after
    // unloading its screen. PS2 inlines it (PPCTarget::~PPCTarget).
    void UIObjectBaseClean()
    {
        if (mEnabled) {
            mGetVariableTable->UnInstallAllCommands(mGetVariableFunctor);
            mSetVariableTable->UnInstallAllCommands(mSetVariableFunctor);
            mGetLocalizableTable->UnInstallAllCommands(mGetLocalizableFunctor);
            if (mUpdateFunctor)
                mUpdateTable->UnInstallEntry(mUpdateFunctor);
            if (mDrawFunctor)
                mDrawTable->UnInstallEntry(mDrawFunctor);
            if (mUserDrawTable)
                mUserDrawTable->UnInstallAllName(mBankName);
            if (m2D)
                m2D->UnInstallAllEntries(mBankName);
            if (m3D)
                m3D->UnInstallAllEntries(mBankName);
            if (mAudio)
                mAudio->UnInstallAllEntries(mBankName);
        }
    }

    // Wii: varcmp, true when two variable names are equal. PS2 inlines it everywhere
    // (FCMTarget::SetVariable).
    static bool varcmp(const char *a, const char *b) { return strcmp(a, b) == 0; }
};

#ifndef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
inline UIObjectBase::~UIObjectBase() {}
#endif

// The start of every target's constructor: the five functors, bound to its own functions. A macro
// because the code differs when a function template does it (HUDTarget). Name ours. The casts give
// the two getters their Wii return types.
#define UI_OBJECT_FUNCTORS(Target)                                                                 \
    typedef char *(Target::*GetVariableFunc)(const char *);                                        \
    typedef u16 *(Target::*GetLocalizableFunc)(const char *);                                      \
    mGetVariableFunctor = makeFunctor((CBFunctor1wRet<const char *, char *> *)0, *this,            \
                                      (GetVariableFunc)&Target::GetVariable);                      \
    mSetVariableFunctor = makeFunctor((CBFunctor2<const char *, const char *> *)0, *this,          \
                                      &Target::SetVariable);                                       \
    mGetLocalizableFunctor = makeFunctor((CBFunctor1wRet<const char *, u16 *> *)0, *this,          \
                                         (GetLocalizableFunc)&Target::GetLocalizable);             \
    mUpdateFunctor = makeFunctor((CBFunctor0 *)0, *this, &Target::Update);                         \
    mDrawFunctor = makeFunctor((CBFunctor1<ERC *> *)0, *this, &Target::Draw)

#endif
