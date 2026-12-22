#ifndef APTACTIONINTERPRETER_H
#define APTACTIONINTERPRETER_H

#include "common/types.h"
#include "AptValue.h"
#include "AptValuePtrStack.h"

// Wii: AptActionSetup, what PrepareForExecution would save for CleanupAfterExecution. Neither
// reads it on PS2, and it is empty: two of them are a byte apart in runActions' frame.
class AptActionSetup {
};
class AptCIH;

// Wii: NameStringType, which form of a clip's name _getNameString writes. getName asks for 1.
enum NameStringType {
    NameStringType_Unnamed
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

    int GetSize() const { return mSize; }
    // Counts down from the top: 0 is the last one pushed.
    T *At(int index) const { return mData[mSize - index - 1]; }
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
class AptCharacterInst;
struct AptConstFile;
class AptScriptFunctionBase;

// Wii: AptActionInterpreter (AptActionInterpreter.cpp), the ActionScript bytecode
// interpreter. Only what the matched functions use is placed.
class AptActionInterpreter {
public:
    void shutdown(); // 0x364510
    // Wii: LocalContextT, what a run of actions works on.
    struct LocalContextT {
        int field_0x0;      // 0x0
        AptValue *mScope;   // 0x4: the clip whose actions run (next/prevFrame step it)
        AptValue *mContext; // 0x8: the target, counted (SetTarget2)
        int field_0xC;      // 0xC: cleared when SetTarget2 sets a target
        int field_0x10;     // 0x10
        int mReturned;      // 0x14: set by the return action (a bool on Wii, a word here)
    };

    AptBasePtrStack<AptValue> mStack; // 0x0: the operand stack
    u8 pad_0xC[0x18];
    AptValuePtrStack<AptValue> mContexts; // 0x24: the clips whose functions run (runActions)
    AptScriptFunctionBase *mFunction; // 0x30: the script function running, 0 outside one
    u8 pad_0x34[0x8];
    AptInputEvent mInput;   // 0x3C: the key press being handled, what the Key methods report
    u8 pad_0x40[0x14];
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
    // Returns where in the stream it stopped.
    const unsigned char *runStream(const unsigned char *stream, AptCIH *cih, int length,
                                   AptCharacterInst *animation); // 0x36A028
    void callFunction(AptValue *thisValue, AptValue *function, int count); // 0x367E70
    AptValue *getVariable(AptValue *scope, AptValue *context, const EAStringC *name, int a, int b, int c); // 0x367848
    int setVariable(AptValue *scope, AptValue *context, const EAStringC *name, AptValue *value, int a, int b,
                    int c); // 0x365690
    // Wii: new name(args...): the constructor called name with count arguments from the stack.
    AptValue *_createObject(AptValue *scope, AptValue *context, const EAStringC *name, int count,
                            bool isNew); // 0x368698
    void _doEnumerate(AptValue *scope, AptValue *context); // 0x369AA0
    void loadVariables(AptValue *target, AptValue *context, const EAStringC *url); // 0x364F30
    // ASSetPropFlags does nothing in this build.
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

    // Out of line on Wii; inlined on PS2.
    AptValue *stackAt(int index) const { return mStack.At(index); }
    void stackPushNoInc(AptValue *value) { mStack.PushNoInc(value); }
    void stackPush(AptValue *value) { mStack.Push(value); }
    void stackPopNoDec() { mStack.PopNoDec(); }
    void stackPop() { mStack.Pop(); }
    void stackPop(int count) { mStack.Pop(count); }
    void stackSafePop(int count) { mStack.SafePop(count); }
    void stackPopAndPush(int count, AptValue *value) { mStack.PopAndPush(count, value); }

    // Out of line on Wii (_AptActions.h); inlined on PS2.
    int hasThrownValue() const { return mThrownValue != 0; }
    AptValue *getThrownValue() const { return mThrownValue; }
    void clearThrownValue()
    {
        mThrownValue->Release(__PRETTY_FUNCTION__, APTACTIONS_H_FILE, 0x297);
        mThrownValue = 0;
    }
};

// Wii: gAptActionInterpreter, the one interpreter.
extern AptActionInterpreter gAptActionInterpreter; // 0x529958

#endif
