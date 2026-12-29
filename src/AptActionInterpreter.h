#ifndef APTACTIONINTERPRETER_H
#define APTACTIONINTERPRETER_H

#include "common/types.h"
#include "AptValue.h"
#include "AptValuePtrStack.h"
#include "AptConstantPool.h"

// Wii: AptActionSetup, what PrepareForExecution would save for CleanupAfterExecution. Neither
// reads it on PS2, and it is empty: two of them are a byte apart in runActions' frame.
class AptActionSetup {
};
class AptCIH;
struct AptInitParmsT;

// Wii: NameStringType, which form of a clip's name _getNameString writes. getName asks for 1.
enum NameStringType {
    NameStringType_Slash, // "/clip/clip"
    NameStringType_Dot    // "_level0.clip.clip"
};

// Wii: a clip's path name, written into name.
void _getNameString(AptCIH *cih, EAStringC &name, NameStringType type); // 0x367188

#define APTACTIONS_H_FILE APT_SOURCE_DIR "_AptActions.h"
#define APTBASEPTRSTACK_H_FILE APT_SOURCE_DIR "_AptBasePtrStack.h"
#define APTACTIONINTERPRETER_FILE APT_SOURCE_DIR "AptActionInterpreter.cpp"

// Wii: AptBasePtrStack<T> (_AptBasePtrStack.h), a stack of counted pointers. Its accessors
// are out of line on Wii and inlined on PS2.
template <class T> class AptBasePtrStack {
public:
    int mSize;     // 0x0
    int mCapacity; // 0x4
    T **mData;     // 0x8

    void Init(int capacity)
    {
        mCapacity = capacity;
        mData = (T **)gpNonGCPoolManager->Allocate(mCapacity * sizeof(T *));
    }
    void Shutdown()
    {
        if (mData)
            gpNonGCPoolManager->Deallocate(mData, mCapacity * sizeof(T *));
        mCapacity = 0;
        mSize = 0;
        mData = 0;
    }
    int GetSize() const { return mSize; }
    // Counts down from the top: 0 is the last one pushed.
    T *At(int index) const { return mData[mSize - index - 1]; }
    T *Top() { return mData[mSize - 1]; }
    void PushNoInc(T *value) { mData[mSize++] = value; }
    void Push(T *value)
    {
        mData[mSize++] = value;
        value->AddRef(__PRETTY_FUNCTION__, APTBASEPTRSTACK_H_FILE, 0x8A);
    }
    // Drops the top without releasing it, for a value that moves elsewhere.
    void PopNoDec()
    {
        if (mSize > 0)
            mSize--;
    }
    void Pop()
    {
        if (mSize > 0) {
            mData[mSize - 1]->Release(__PRETTY_FUNCTION__, APTBASEPTRSTACK_H_FILE, 0xA0);
            mSize--;
        }
    }
    // Pop(int) with a guard against a count below one.
    void SafePop(int count)
    {
        if (count <= 0)
            return;
        if (mSize >= count) {
            for (int i = 1; i <= count; i++)
                mData[mSize - i]->Release(__PRETTY_FUNCTION__, APTBASEPTRSTACK_H_FILE, 0xFB);
            mSize -= count;
        }
    }
    // Replaces the top count values with one.
    void PopAndPush(int count, T *value)
    {
        if (mSize >= count) {
            value->AddRef(__PRETTY_FUNCTION__, APTBASEPTRSTACK_H_FILE, 0xD3);
            for (int i = 1; i <= count; i++)
                mData[mSize - i]->Release(__PRETTY_FUNCTION__, APTBASEPTRSTACK_H_FILE, 0xDC);
            mData[mSize - count] = value;
            mSize -= count - 1;
        }
    }
    void Pop(int count)
    {
        if (mSize >= count) {
            for (int i = 1; i <= count; i++)
                mData[mSize - i]->Release(__PRETTY_FUNCTION__, APTBASEPTRSTACK_H_FILE, 0xB4);
            mSize -= count;
        }
    }
};

// Wii: URL escaping in place: %XY for each character that needs it, and back.
void _escape(EAStringC &text);   // 0x36A440
void _unEscape(EAStringC &text); // 0x36A630

// Wii: a new string of first's text then second's. The operands come in stack order, the
// top (second) first.
AptValue *_concatAsStrings(AptValue *second, AptValue *first); // 0x369DE0

// Wii: gaszPropertyNames, the StringPool code of each numbered clip property (_x, _y, ...)
// that GetProperty and SetProperty name by index.
extern int gaszPropertyNames[]; // 0x49DFA0

// One input event, packed in a word (AptKey's methods read it back).
struct AptInputEvent {
    // Bits 0-1: 1 while the key is down. Bits 2-9: 0 for the keyboard, else the pad's number
    // plus 2. Bits 17-31: a character, or a button below 0x14.
    unsigned int mPacked;

    int GetState() const { return mPacked & 3; }
    int GetController() const { return (mPacked >> 2) & 0xff; }
    int GetCode() const { return mPacked >> 17; }
};

class AptActionInterpreter;
class AptObject;
class AptCharacterInst;
struct AptConstFile;
class AptScriptFunctionBase;

// Wii: AptActionInterpreter (AptActionInterpreter.cpp), the ActionScript bytecode
// interpreter. Only what the matched functions use is placed.
class AptActionInterpreter {
public:
    void initialize(const AptInitParmsT &parms); // 0x364440
    void shutdown();                             // 0x364510
    // Wii: LocalContextT, what a run of actions works on.
    struct LocalContextT {
        const unsigned char *mStream; // 0x0: the next byte of the actions
        AptValue *mScope;   // 0x4: the clip whose actions run (next/prevFrame step it)
        AptValue *mContext; // 0x8: the target, counted (SetTarget2)
        const unsigned char *mWithEnd; // 0xC: where the with block ends (runStream)
        AptValue *mGlobal;  // 0x10: runStream looks up the variable of string 0xA0
        int mReturned;      // 0x14: set by the return action (a bool on Wii, a word here)
        AptCharacterInst *mAnimation; // 0x18: passed on to runStream by the try action
    };

    AptBasePtrStack<AptValue> mStack; // 0x0: the operand stack
    AptValuePtrStack<AptValue> mThisStack; // 0xC: the objects whose methods run (CallMethod)
    AptValuePtrStack<AptValue> mStack18; // 0x18: made and freed with the others; no use seen
    AptValuePtrStack<AptValue> mContexts; // 0x24: the clips whose functions run (runActions)
    AptScriptFunctionBase *mFunction; // 0x30: the script function running, 0 outside one
    AptConstantPool mConstants; // 0x34: the dictionary the PushString actions index
    AptInputEvent mInput;   // 0x3C: the key press being handled, what the Key methods report
    u8 field_0x40[0x10];    // 0x40: cleared at the start
    u8 pad_0x50[0x4];
    AptValue *mThrownValue; // 0x54: what a throw action left, released after the run
    int mStackFloor;        // 0x58: pop leaves the values below this alone
    int mShuttingDown;      // 0x5C: name ours; AptShutdown sets it

    // Wii: opens a register frame for a run of actions and returns the old frame's base,
    // which CleanupAfterExecution gives back.
    void *PrepareForExecution(AptActionSetup *setup);              // 0x3685C0
    void CleanupAfterExecution(void *base, AptActionSetup *setup); // 0x3685E0
    static void getName(AptCIH *cih, EAStringC &name);             // 0x367500
    static void getName2(AptCIH *cih, EAStringC &name);            // 0x3673B8
    // Wii: the member called name, looked up from the two scopes.
    static AptValue *getObject(AptValue *scope, AptValue *context, const EAStringC *name); // 0x3651E0
    // Wii: the object a path names, with the last part of the path in name. A plain name
    // (no character below '0' and no ':') with no context is the scope itself and returns 0.
    // Both return whether the path started at the root ("/").
    static int getContext(AptValue *scope, AptValue *context, const EAStringC *path, AptValue **object,
                          EAStringC &name); // 0x365310
    static int getContext(AptValue *scope, AptValue *context, const EAStringC *path, AptValue **object,
                          char *name); // 0x365480
    // Wii: a clip or an object stands for itself; a string names a member to look up.
    // Anything else leaves *object alone.
    static void valueToObject(AptValue *scope, AptValue *context, AptValue *value, AptValue **object); // 0x367D80

    // Wii: the first name=value pair of a query string, both unescaped. Returns the next
    // pair, or 0 when there is no '=' before the next '&' or the end.
    const char *urlDecode(const char *text, EAStringC &name, EAStringC &value); // 0x36A788

    // "FSCommand:" urls go to the game's callback instead of being loaded.
    int isFSCommand(const char *url);                    // 0x36A908
    int doFSCommand(const char *url, const char *args);  // 0x36A950

    // Wii: duplicateMovieClip: a copy of source named name at depth, under source's parent;
    // returns the copy, or the undefined value.
    AptValue *_doCloneSprite(AptCIH *scope, AptValue *context, AptValue *source, AptValue *name, int depth,
                             AptValue *initObject); // 0x3675B8
    // Wii: the variable called name, looked up from the two scopes (a path with slashes or
    // dots walks to its clip first).
    // Wii: calls function with count arguments from the stack, this being thisValue.
    // Turns the offsets in a stream into pointers (constants 0: and back), counting in count.
    static void _parseStream(unsigned char *stream, unsigned char *data, AptConstFile *constants, int *count); // 0x3645F0
    static void unresolveStream(unsigned char *stream, unsigned char *data, int *count); // 0x364EF0
    static void resolveStream(unsigned char *stream, unsigned char *data, AptConstFile *constants, int *count); // 0x364F10
    // Returns where in the stream it stopped. The default arguments show in its debug string.
    const unsigned char *runStream(const unsigned char *stream, AptCIH *cih, int length = -1,
                                   AptCharacterInst *animation = 0); // 0x36A028
    void callFunction(AptValue *thisValue, AptValue *function, int count); // 0x367E70
    AptValue *getVariable(AptValue *scope, AptValue *context, const EAStringC *name, int unused, int useScopeChain,
                          int isMember); // 0x367848
    int setVariable(AptValue *scope, AptValue *context, const EAStringC *name, AptValue *value,
                    int useScopeChain, int useParentScopes, int isMember); // 0x365690
    // Wii: new name(args...): the constructor called name with count arguments from the stack.
    // The return type and the default arguments show in its debug string.
    AptObject *_createObject(AptValue *scope, AptValue *context, const AptNativeString *name, int count = 0,
                             bool construct = true); // 0x368698
    void _doEnumerate(AptValue *scope, AptValue *context); // 0x369AA0
    void loadVariables(AptValue *target, AptValue *context, const EAStringC *url); // 0x364F30
    // ASSetPropFlags does nothing in this build.
    static AptValue *cbCallMethod_setInterval(AptValue *object, int argCount);   // 0x365B98
    static AptValue *cbCallMethod_clearInterval(AptValue *object, int argCount); // 0x365FD8
    static AptValue *cbCallMethod_boolean(AptValue *object, int argCount);       // 0x366988
    static AptValue *cbCallMethod_isNaN(AptValue *object, int argCount);         // 0x366148
    static AptValue *cbCallMethod_ASSetPropFlags(AptValue *object, int argCount); // 0x367178
    // The global escape() and unescape(): a string argument escaped or unescaped; anything
    // else gives an empty string.
    static AptValue *cbCallMethod_unescape(AptValue *object, int argCount); // 0x366640
    static AptValue *cbCallMethod_escape(AptValue *object, int argCount);   // 0x3667F8

    // The action handlers, one per opcode.
    static void _FunctionAptActionNextFrame(AptActionInterpreter *interp, LocalContextT *context);  // 0x36A9A8
    static void _FunctionAptActionPrevFrame(AptActionInterpreter *interp, LocalContextT *context);  // 0x36A9F8
    static void _FunctionAptActionPop(AptActionInterpreter *interp, LocalContextT *context);        // 0x36CE68
    static void _FunctionAptActionToInteger(AptActionInterpreter *interp, LocalContextT *context);  // 0x36CF18
    static void _FunctionAptActionGetVariable(AptActionInterpreter *interp, LocalContextT *context); // 0x36D0D8
    static void _FunctionAptActionSetVariable(AptActionInterpreter *interp, LocalContextT *context); // 0x36D230
    static void _FunctionAptActionToString(AptActionInterpreter *interp, LocalContextT *context);   // 0x373320
    static void _FunctionAptActionStringAdd(AptActionInterpreter *interp, LocalContextT *context);  // 0x36D508
    static void _FunctionAptActionSetTarget2(AptActionInterpreter *interp, LocalContextT *context); // 0x36D3A8
    static void _FunctionAptActionInitArray(AptActionInterpreter *interp, LocalContextT *context);  // 0x36F6C8
    static void _FunctionAptActionNewObject(AptActionInterpreter *interp, LocalContextT *context);  // 0x36F310
    static void _FunctionAptActionTargetPath(AptActionInterpreter *interp, LocalContextT *context); // 0x36FFF8
    static void _FunctionAptActionDefineLocal(AptActionInterpreter *interp, LocalContextT *context);  // 0x36ECD0
    static void _FunctionAptActionDefineLocal2(AptActionInterpreter *interp, LocalContextT *context); // 0x36F530
    static void _FunctionAptActionSubString(AptActionInterpreter *interp, LocalContextT *context);  // 0x36CAC0
    static void _FunctionAptActionTrace(AptActionInterpreter *interp, LocalContextT *context);      // 0x36DCE8
    static void _FunctionAptActionInitObject(AptActionInterpreter *interp, LocalContextT *context); // 0x36F890
    static void _FunctionAptActionGetMember(AptActionInterpreter *interp, LocalContextT *context);  // 0x3737D0
    static void _FunctionAptActionCallFunction(AptActionInterpreter *interp, LocalContextT *context); // 0x36EE30
    static void _FunctionAptActionSetMember(AptActionInterpreter *interp, LocalContextT *context);  // 0x373C60
    static void _FunctionAptActionDelete(AptActionInterpreter *interp, LocalContextT *context);     // 0x36E888
    static void _FunctionAptActionDelete2(AptActionInterpreter *interp, LocalContextT *context);    // 0x36EAE0
    static void _FunctionAptActionSubtract(AptActionInterpreter *interp, LocalContextT *context);   // 0x36AEF0
    static void _FunctionAptActionModulo(AptActionInterpreter *interp, LocalContextT *context);     // 0x36F0B0
    static void _FunctionAptActionIncrement(AptActionInterpreter *interp, LocalContextT *context);  // 0x373FE8
    static void _FunctionAptActionDecrement(AptActionInterpreter *interp, LocalContextT *context);  // 0x374288
    static void _FunctionAptActionGetProperty(AptActionInterpreter *interp, LocalContextT *context); // 0x36D748
    static void _FunctionAptActionSetProperty(AptActionInterpreter *interp, LocalContextT *context); // 0x36D998
    static void _FunctionAptActionCloneSprite(AptActionInterpreter *interp, LocalContextT *context); // 0x36DAE8
    static void _FunctionAptActionStartDragMovie(AptActionInterpreter *interp, LocalContextT *context); // 0x36DF58
    static void _FunctionAptActionRemoveSprite(AptActionInterpreter *interp, LocalContextT *context); // 0x36DBF8
    static void _FunctionAptActionStackSwap(AptActionInterpreter *interp, LocalContextT *context);  // 0x373758
    static void _FunctionAptActionReturn(AptActionInterpreter *interp, LocalContextT *context);     // 0x36F0A0
    static void _FunctionAptActionEnumerate(AptActionInterpreter *interp, LocalContextT *context);  // 0x370360

    // Those of AptActionOpcodes.cpp; their addresses come from the table of handlers at
    // 0x49DFF8 (Wii: sGlobalTable), which runStream indexes by opcode.
    static void _FunctionAptActionEnd(AptActionInterpreter *interp, LocalContextT *context); // 0x36A9A0
    static void _FunctionAptActionPlay(AptActionInterpreter *interp, LocalContextT *context); // 0x36AA48
    static void _FunctionAptActionStop(AptActionInterpreter *interp, LocalContextT *context); // 0x36AB38
    static void _FunctionAptActionToggleQuality(AptActionInterpreter *interp, LocalContextT *context); // 0x36ABC0
    static void _FunctionAptActionStopSounds(AptActionInterpreter *interp, LocalContextT *context); // 0x36ABC8
    static void _FunctionAptActionAdd(AptActionInterpreter *interp, LocalContextT *context); // 0x36ABD0
    static void _FunctionAptActionMultiply(AptActionInterpreter *interp, LocalContextT *context); // 0x36B210
    static void _FunctionAptActionDivide(AptActionInterpreter *interp, LocalContextT *context); // 0x36B530
    static void _FunctionAptActionEquals(AptActionInterpreter *interp, LocalContextT *context); // 0x36B788
    static void _FunctionAptActionLessThan(AptActionInterpreter *interp, LocalContextT *context); // 0x36BA78
    static void _FunctionAptActionAnd(AptActionInterpreter *interp, LocalContextT *context); // 0x36BDA8
    static void _FunctionAptActionOr(AptActionInterpreter *interp, LocalContextT *context); // 0x36C098
    static void _FunctionAptActionNot(AptActionInterpreter *interp, LocalContextT *context); // 0x36C398
    static void _FunctionAptActionStringEquals(AptActionInterpreter *interp, LocalContextT *context); // 0x36C518
    static void _FunctionAptActionStringLength(AptActionInterpreter *interp, LocalContextT *context); // 0x36C8B8
    static void _FunctionAptActionStopDragMovie(AptActionInterpreter *interp, LocalContextT *context); // 0x36E278
    static void _FunctionAptActionStringLessThan(AptActionInterpreter *interp, LocalContextT *context); // 0x36E2E0
    static void _FunctionAptActionRandom(AptActionInterpreter *interp, LocalContextT *context); // 0x36E2E8
    static void _FunctionAptActionMBLength(AptActionInterpreter *interp, LocalContextT *context); // 0x36E4A0
    static void _FunctionAptActionCharToAscii(AptActionInterpreter *interp, LocalContextT *context); // 0x36E4A8
    static void _FunctionAptActionAsciiToChar(AptActionInterpreter *interp, LocalContextT *context); // 0x36E4B0
    static void _FunctionAptActionGetTimer(AptActionInterpreter *interp, LocalContextT *context); // 0x36E750
    static void _FunctionAptActionMBSubString(AptActionInterpreter *interp, LocalContextT *context); // 0x36E870
    static void _FunctionAptActionMBCharToAscii(AptActionInterpreter *interp, LocalContextT *context); // 0x36E878
    static void _FunctionAptActionMBAsciiToChar(AptActionInterpreter *interp, LocalContextT *context); // 0x36E880
    static void _FunctionAptActionTypeOf(AptActionInterpreter *interp, LocalContextT *context); // 0x36FBD8
    static void _FunctionAptActionAdd2(AptActionInterpreter *interp, LocalContextT *context); // 0x370380
    static void _FunctionAptActionLessThan2(AptActionInterpreter *interp, LocalContextT *context); // 0x370C30
    static void _FunctionAptActionEquals2(AptActionInterpreter *interp, LocalContextT *context); // 0x371868
    static void _FunctionAptActionToNumber(AptActionInterpreter *interp, LocalContextT *context); // 0x372B90
    static void _FunctionAptActionPushDuplicate(AptActionInterpreter *interp, LocalContextT *context); // 0x3736F8
    static void _FunctionAptActionCallMethod(AptActionInterpreter *interp, LocalContextT *context); // 0x374528
    static void _FunctionAptActionNewMethod(AptActionInterpreter *interp, LocalContextT *context); // 0x3750A8
    static void _FunctionAptActionEnumerate2(AptActionInterpreter *interp, LocalContextT *context); // 0x375328
    static void _FunctionAptActionBitAnd(AptActionInterpreter *interp, LocalContextT *context); // 0x375348
    static void _FunctionAptActionBitOr(AptActionInterpreter *interp, LocalContextT *context); // 0x375568
    static void _FunctionAptActionBitXor(AptActionInterpreter *interp, LocalContextT *context); // 0x375788
    static void _FunctionAptActionBitLShift(AptActionInterpreter *interp, LocalContextT *context); // 0x3759A8
    static void _FunctionAptActionBitRShift(AptActionInterpreter *interp, LocalContextT *context); // 0x375BC8
    static void _FunctionAptActionBitURShift(AptActionInterpreter *interp, LocalContextT *context); // 0x375DE8
    static void _FunctionAptActionStrictEquals(AptActionInterpreter *interp, LocalContextT *context); // 0x375DF0
    static void _FunctionAptActionGreater(AptActionInterpreter *interp, LocalContextT *context); // 0x376398
    static void _FunctionAptActionGotoFrame(AptActionInterpreter *interp, LocalContextT *context); // 0x376790
    static void _FunctionAptActionGetUrl(AptActionInterpreter *interp, LocalContextT *context); // 0x376890
    static void _FunctionAptActionStoreRegister(AptActionInterpreter *interp, LocalContextT *context); // 0x376A40
    static void _FunctionAptActionDefineDictionary(AptActionInterpreter *interp, LocalContextT *context); // 0x376A90
    static void _FunctionAptActionWaitForFrame(AptActionInterpreter *interp, LocalContextT *context); // 0x376AC8
    static void _FunctionAptActionSetTarget(AptActionInterpreter *interp, LocalContextT *context); // 0x376AD0
    static void _FunctionAptActionGotoLabel(AptActionInterpreter *interp, LocalContextT *context); // 0x376C60
    static void _FunctionAptActionWith(AptActionInterpreter *interp, LocalContextT *context); // 0x376D50
    static void _FunctionAptActionPush(AptActionInterpreter *interp, LocalContextT *context); // 0x376E70
    static void _FunctionAptActionGetUrl2(AptActionInterpreter *interp, LocalContextT *context); // 0x376FD8
    static void _FunctionAptActionDefineFunction(AptActionInterpreter *interp, LocalContextT *context); // 0x3774A8
    static void _FunctionAptActionDefineFunction2(AptActionInterpreter *interp, LocalContextT *context); // 0x377670
    static void _FunctionAptActionBranchIfTrue(AptActionInterpreter *interp, LocalContextT *context); // 0x3777C0
    static void _FunctionAptActionCallFrame(AptActionInterpreter *interp, LocalContextT *context); // 0x3778B8
    static void _FunctionAptActionGotoFrame2(AptActionInterpreter *interp, LocalContextT *context); // 0x377A70
    static void _FunctionAptActionBranchAlways(AptActionInterpreter *interp, LocalContextT *context); // 0x377D78
    static void _FunctionAptActionPushThis(AptActionInterpreter *interp, LocalContextT *context); // 0x377DE0
    static void _FunctionAptActionPushGlobal(AptActionInterpreter *interp, LocalContextT *context); // 0x377F48
    static void _FunctionAptActionPush0(AptActionInterpreter *interp, LocalContextT *context); // 0x3780B0
    static void _FunctionAptActionPush1(AptActionInterpreter *interp, LocalContextT *context); // 0x3781C0
    static void _FunctionAptActionPushTrue(AptActionInterpreter *interp, LocalContextT *context); // 0x3782D8
    static void _FunctionAptActionPushFalse(AptActionInterpreter *interp, LocalContextT *context); // 0x3783F0
    static void _FunctionAptActionPushNULL(AptActionInterpreter *interp, LocalContextT *context); // 0x378500
    static void _FunctionAptActionPushUndefined(AptActionInterpreter *interp, LocalContextT *context); // 0x378560
    static void _FunctionAptActionCallFuncAndPop(AptActionInterpreter *interp, LocalContextT *context); // 0x3785C0
    static void _FunctionAptActionCallFuncSetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x378658
    static void _FunctionAptActionCallMethodPop(AptActionInterpreter *interp, LocalContextT *context); // 0x3786C0
    static void _FunctionAptActionCallMethodSetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x378758
    static void _FunctionAptActionPushThisVariable(AptActionInterpreter *interp, LocalContextT *context); // 0x3787C0
    static void _FunctionAptActionPushGlobalVariable(AptActionInterpreter *interp, LocalContextT *context); // 0x378848
    static void _FunctionAptActionPushZeroSetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x3788A8
    static void _FunctionAptActionPushString(AptActionInterpreter *interp, LocalContextT *context); // 0x3789D0
    static void _FunctionAptActionPushStringDictByte(AptActionInterpreter *interp, LocalContextT *context); // 0x378B88
    static void _FunctionAptActionPushStringDictWord(AptActionInterpreter *interp, LocalContextT *context); // 0x378C08
    static void _FunctionAptActionPushStringGetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x378C98
    static void _FunctionAptActionPushStringGetMember(AptActionInterpreter *interp, LocalContextT *context); // 0x378DD8
    static void _FunctionAptActionPushStringSetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x378FA8
    static void _FunctionAptActionPushStringSetMember(AptActionInterpreter *interp, LocalContextT *context); // 0x379178
    static void _FunctionAptActionStringDictByteGetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x379348
    static void _FunctionAptActionStringDictByteGetMember(AptActionInterpreter *interp, LocalContextT *context); // 0x379408
    static void _FunctionAptActionDictCallFuncPop(AptActionInterpreter *interp, LocalContextT *context); // 0x3794A8
    static void _FunctionAptActionDictCallFuncSetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x3795C0
    static void _FunctionAptActionDictCallMethodPop(AptActionInterpreter *interp, LocalContextT *context); // 0x379690
    static void _FunctionAptActionDictCallMethodSetVar(AptActionInterpreter *interp, LocalContextT *context); // 0x3797A8
    static void _FunctionAptActionPushFloat(AptActionInterpreter *interp, LocalContextT *context); // 0x379878
    static void _FunctionAptActionPushByte(AptActionInterpreter *interp, LocalContextT *context); // 0x379A00
    static void _FunctionAptActionPushWord(AptActionInterpreter *interp, LocalContextT *context); // 0x379B28
    static void _FunctionAptActionPushDWord(AptActionInterpreter *interp, LocalContextT *context); // 0x379C68
    static void _FunctionAptActionBranchIfFalse(AptActionInterpreter *interp, LocalContextT *context); // 0x379DB8
    static void _FunctionAptActionExtends(AptActionInterpreter *interp, LocalContextT *context); // 0x379EB0
    static void _FunctionAptActionInstanceOf(AptActionInterpreter *interp, LocalContextT *context); // 0x37A400
    static void _FunctionAptActionCastOp(AptActionInterpreter *interp, LocalContextT *context); // 0x37A678
    static void _FunctionAptActionImplementsOp(AptActionInterpreter *interp, LocalContextT *context); // 0x37A8E8
    static void _FunctionAptActionTry(AptActionInterpreter *interp, LocalContextT *context); // 0x37ACE0
    static void _FunctionAptActionThrow(AptActionInterpreter *interp, LocalContextT *context); // 0x37B030

    // Out of line on Wii; inlined on PS2.
    AptValue *stackAt(int index) const { return mStack.At(index); }
    // Wii: whether value is an instance of type.
    static bool isObjectOfType(AptValue *value, AptValue *type); // 0x37A298
    void stackPushIndirect(AptValue *value);
    void stackPushNoInc(AptValue *value) { mStack.PushNoInc(value); }
    void stackPush(AptValue *value) { mStack.Push(value); }
    void stackPopNoDec() { mStack.PopNoDec(); }
    void stackPop() { mStack.Pop(); }
    void stackPop(int count) { mStack.Pop(count); }
    void stackSafePop(int count) { mStack.SafePop(count); }
    void stackPopAndPush(int count, AptValue *value) { mStack.PopAndPush(count, value); }

    // Out of line on Wii (_AptActions.h); inlined on PS2.
    int doUnwindStack() const { return mThrownValue != 0; }
    int hasThrownValue() const { return mThrownValue != 0; }
    void throwValue(AptValue *value)
    {
        value->AddRef(__PRETTY_FUNCTION__, APTACTIONS_H_FILE, 0x291);
        mThrownValue = value;
    }
    AptValue *getThrownValue() const { return mThrownValue; }
    void clearThrownValue()
    {
        mThrownValue->Release(__PRETTY_FUNCTION__, APTACTIONS_H_FILE, 0x297);
        mThrownValue = 0;
    }
};

// Wii: gAptActionInterpreter, the one interpreter.
extern AptActionInterpreter gAptActionInterpreter; // 0x529958
// The handlers by opcode, 0x49DFF8.
extern void (*sGlobalTable[])(AptActionInterpreter *interp, AptActionInterpreter::LocalContextT *context);

#endif
