// The float and integer values' inline functions come after AptValue's inline bodies.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptMiscObjects.h"
#include "_Apt.h"
#include "AptFloat.h"
#include "AptInteger.h"
#include "AptBoolean.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "Apt.h"
#include "AptCIH.h"
#include "AptNativeFunction.h"

#define APTMISCOBJECTS_CPP APT_SOURCE_DIR "AptMiscObjects.cpp"

extern "C" {
int abs(int value);
float fabsf(float x);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float asinf(float x);
float acosf(float x);
float atanf(float x);
float atan2f(float y, float x);
float ceilf(float x);
float floorf(float x);
float expf(float x);
float logf(float x);
float powf(float x, float y);
}

// A bare sqrt.s, as in AptCIH.cpp.
static inline float squareRoot(float x)
{
    float root;
    __asm__("sqrt.s %0,%1" : "=f"(root) : "f"(x));
    return root;
}

unsigned int AptRand(); // 0x3A38A0, a Mersenne Twister's next number

AptValue *AptMathObj::sMethod_sin(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(sinf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_cos(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(cosf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_atan2(AptValue *self, int count)
{
    if (count < 2)
        return gpUndefinedValue;
    AptValue *x = gAptActionInterpreter.stackAt(0);
    AptValue *y = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(atan2f(x->toFloat(), y->toFloat()));
}

AptValue *AptMathObj::sMethod_round(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    float value = gAptActionInterpreter.stackAt(0)->toFloat();
    return AptInteger::Create((int)(value > 0.0f ? value + 0.5f : value - 0.5f));
}

AptValue *AptMathObj::sMethod_min(AptValue *self, int count)
{
    if (count < 2)
        return gpUndefinedValue;
    AptValue *a = gAptActionInterpreter.stackAt(0);
    AptValue *b = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(a->toFloat() < b->toFloat() ? a->toFloat() : b->toFloat());
}

AptValue *AptMathObj::sMethod_max(AptValue *self, int count)
{
    if (count < 2)
        return gpUndefinedValue;
    AptValue *a = gAptActionInterpreter.stackAt(0);
    AptValue *b = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(a->toFloat() > b->toFloat() ? a->toFloat() : b->toFloat());
}

AptValue *AptMathObj::sMethod_abs(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    AptValue *value = gAptActionInterpreter.stackAt(0);
    if (value->isInteger())
        return AptInteger::Create(abs(value->toInteger()));
    return AptFloat::Create(fabsf(value->toFloat()));
}

AptValue *AptMathObj::sMethod_acos(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(acosf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_asin(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(asinf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_atan(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(atanf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_ceil(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(ceilf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_exp(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(expf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_floor(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(floorf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_log(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(logf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_pow(AptValue *self, int count)
{
    if (count < 2)
        return gpUndefinedValue;
    AptValue *x = gAptActionInterpreter.stackAt(0);
    AptValue *y = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(powf(x->toFloat(), y->toFloat()));
}

// 0 to 1.
AptValue *AptMathObj::sMethod_random(AptValue *self, int count)
{
    return AptFloat::Create(AptRand() / 4294967296.0f);
}

AptValue *AptMathObj::sMethod_sqrt(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(squareRoot(gAptActionInterpreter.stackAt(0)->toFloat()));
}

AptValue *AptMathObj::sMethod_tan(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    return AptFloat::Create(tanf(gAptActionInterpreter.stackAt(0)->toFloat()));
}

inline unsigned int KeyMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    int hash = length;
    switch (hash) {
    default:
    case 8:
        hash += values.mValue[(unsigned char)text[7]];
    case 7:
    case 6:
    case 5:
    case 4:
        hash += values.mValue[(unsigned char)text[3]];
    case 3:
    case 2:
        hash += values.mValue[(unsigned char)text[1]];
        break;
    }
    return hash;
}

const AptMemberName *KeyMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 18 && length >= 2) {
        int key = hash(text, length);
        if (key <= 49 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                if (length == sLengths[index]) {
                    const char *name = sNames[index].mName;
                    if (*text == *name && !memcmp(text + 1, name + 1, length - 1))
                        return &sNames[index];
                }
            }
        }
    }
    return 0;
}

inline unsigned int MathMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *MathMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 6 && length >= 3) {
        int key = hash(text, length);
        if (key <= 49 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                const char *name = sNames[index].mName;
                if (*text == *name && !strcmp(text + 1, name + 1))
                    return &sNames[index];
            } else if (index < -18) {
                // Several names share this hash: sLookup has where they start and how many.
                int offset = -1 - 18 - index;
                const AptMemberName *entry = &sNames[18 + sLookup[offset]];
                const AptMemberName *end = entry + -sLookup[offset + 1];
                while (entry < end) {
                    const char *name = entry->mName;
                    if (*text == *name && !strcmp(text + 1, name + 1))
                        return entry;
                    entry++;
                }
            }
        }
    }
    return 0;
}

inline unsigned int LoadVarsMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *LoadVarsMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 14 && length >= 4) {
        int key = hash(text, length);
        if (key <= 16 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}

// Wii: BUTTONACTIONCODE_TO_KEYCODE, Flash's key code for each pad button.
extern int BUTTONACTIONCODE_TO_KEYCODE[]; // 0x4E98E0
extern "C" const char _ctype_[];

// ctype.h's macro: it evaluates its argument once.
static inline int upper(int c)
{
    return (_ctype_ + 1)[c] & 2 ? c - 'a' + 'A' : c;
}

static inline int keyCode(int code)
{
    if (code >= 0x20 && code <= 0x7e)
        code = upper(code);
    else if (code < 0x14)
        code = BUTTONACTIONCODE_TO_KEYCODE[code];
    return code;
}

AptValue *AptKey::sMethod_isDown(AptValue *self, int count)
{
    AptValue *key = gAptActionInterpreter.stackAt(0);
    if (gAptActionInterpreter.mInput.GetState() == 1) {
        int code = keyCode(gAptActionInterpreter.mInput.GetCode());
        return AptBoolean::Create(code == key->toInteger());
    }
    return AptBoolean::Create(false);
}

AptValue *AptKey::sMethod_isToggled(AptValue *self, int count)
{
    return AptBoolean::Create(false);
}

AptValue *AptKey::sMethod_getCode(AptValue *self, int count)
{
    return AptInteger::Create(keyCode(gAptActionInterpreter.mInput.GetCode()));
}

AptValue *AptKey::sMethod_getAscii(AptValue *self, int count)
{
    int controller = gAptActionInterpreter.mInput.GetController();
    int code = gAptActionInterpreter.mInput.GetCode();
    if (controller == 0)
        return AptInteger::Create(code);
    if (code < 0x14)
        code = BUTTONACTIONCODE_TO_KEYCODE[code];
    return AptInteger::Create(code);
}

AptValue *AptKey::sMethod_getController(AptValue *self, int count)
{
    // Changed in place, here and in getAnalogStickInfo: the game keeps one register for both.
    int controller = gAptActionInterpreter.mInput.GetController();
    controller -= 2;
    return AptInteger::Create(controller);
}

AptValue *AptKey::sMethod_addListener(AptValue *self, int count)
{
    if (count != 1)
        return gpUndefinedValue;
    AptValue *listener = gAptActionInterpreter.stackAt(0);
    if (listener->getIsDefined()) {
        if (listener->isCIH(false) && ((AptCIH *)listener)->getZombieState())
            return gpUndefinedValue;
        if (!gpPool->mKeyListeners.has(listener))
            gpPool->mKeyListeners.add(listener);
    }
    return gpUndefinedValue;
}

AptValue *AptKey::sMethod_removeListener(AptValue *self, int count)
{
    if (count != 1)
        return AptBoolean::Create(false);
    AptValue *listener = gAptActionInterpreter.stackAt(0);
    if (listener->getIsDefined()) {
        if (gpPool->mKeyListeners.has(listener)) {
            gpPool->mKeyListeners.remove(listener);
            return AptBoolean::Create(true);
        }
    }
    return AptBoolean::Create(false);
}

// An object holding the pad and, for a stick event, how far the stick is pushed.
AptValue *AptKey::sMethod_getAnalogStickInfo(AptValue *self, int count)
{
    int controller = 0;
    int code = 0x1f7;
    if (gAptActionInterpreter.mInput.mPacked) {
        code = gAptActionInterpreter.mInput.GetCode();
        controller = gAptActionInterpreter.mInput.GetController();
    }
    AptObject *info = new AptObject((AptVirtualFunctionTable_Indices)0x1b, 8);
    controller -= 2;
    AptValue *pad = AptInteger::Create(controller);
    info->Set(StringPool::GetString(0x2f), pad);
    EAStringC name("fXAxisValue");
    if (code == 0x1f5) {
        AptValue *x = AptFloat::Create(gpPool->mLeftStickX);
        AptValue *y = AptFloat::Create(gpPool->mLeftStickY);
        info->Set(&name, x);
        name = EAStringC("fYAxisValue");
        info->Set(&name, y);
    } else if (code == 0x1f6) {
        AptValue *x = AptFloat::Create(gpPool->mRightStickX);
        AptValue *y = AptFloat::Create(gpPool->mRightStickY);
        name = EAStringC("fXAxisValue");
        info->Set(&name, x);
        name = EAStringC("fYAxisValue");
        info->Set(&name, y);
    }
    return info;
}

// load(url): forgets the members and starts loading new ones.
AptValue *AptLoadVars::sMethod_load(AptValue *self, int count)
{
    ((AptLoadVars *)self)->mLoaded = 0;
    if (count <= 0 || count > 1)
        return AptBoolean::Create(false);
    AptValue *first = gAptActionInterpreter.stackAt(0);
    EAStringC url;
    first->toString(url);
    AptNativeHash *hash = self->GetNativeHashVirtual();
    if (!hash)
        return AptBoolean::Create(false);
    for (AptHashItem *item = hash->GetFirstItem(); item; item = hash->GetNextItem(item)) {
        if (!item->mKey.EqualInline(*StringPool::GetString(0)) &&
            !item->mKey.EqualInline(*StringPool::GetString(0x78)))
            hash->Unset(&item->mKey);
    }
    gAptActionInterpreter.loadVariables(self, 0, &url);
    ((AptLoadVars *)self)->mLoaded = 1;
    return AptBoolean::Create(true);
}

// send(url, target, method)
AptValue *AptLoadVars::sMethod_send(AptValue *self, int count)
{
    if (count <= 0 || count > 3)
        return AptBoolean::Create(false);
    AptValue *first = gAptActionInterpreter.stackAt(0);
    EAStringC url;
    first->toString(url);
    EAStringC target;
    if (count > 1)
        gAptActionInterpreter.stackAt(1)->toString(target);
    EAStringC method;
    if (count > 2)
        gAptActionInterpreter.stackAt(2)->toString(method);
    EAStringC members = self->urlEncode();
    gAptFuncs.mSendVariables(url.c_str(), target.c_str(), method.c_str(), members.c_str(), 0);
    return AptBoolean::Create(true);
}

// sendAndLoad(url, target, method): the answer goes to the object target. The members cleared
// are this object's, not the target's.
AptValue *AptLoadVars::sMethod_sendAndLoad(AptValue *self, int count)
{
    ((AptLoadVars *)self)->mLoaded = 0;
    if (count <= 0 || count > 3)
        return AptBoolean::Create(false);
    AptValue *first = gAptActionInterpreter.stackAt(0);
    EAStringC url;
    first->toString(url);
    AptValue *target = 0;
    EAStringC targetName;
    if (count > 1)
        target = gAptActionInterpreter.stackAt(1);
    EAStringC method;
    if (count > 2)
        gAptActionInterpreter.stackAt(2)->toString(method);
    EAStringC members = self->urlEncode();
    gAptFuncs.mSendVariables(url.c_str(), targetName.c_str(), method.c_str(), members.c_str(), 1);
    AptNativeHash *hash = self->GetNativeHashVirtual();
    if (!hash)
        return AptBoolean::Create(false);
    for (AptHashItem *item = hash->GetFirstItem(); item; item = hash->GetNextItem(item)) {
        if (!item->mKey.EqualInline(*StringPool::GetString(0)) &&
            !item->mKey.EqualInline(*StringPool::GetString(0x78)))
            hash->Unset(&item->mKey);
    }
    gAptActionInterpreter.loadVariables(target, 0, 0);
    ((AptLoadVars *)self)->mLoaded = 1;
    return AptBoolean::Create(true);
}

AptValue *AptLoadVars::sMethod_getBytesTotal(AptValue *self, int count)
{
    return AptFloat::Create(gAptFuncs.mGetBytesTotal(0, 3));
}

AptValue *AptLoadVars::sMethod_getBytesLoaded(AptValue *self, int count)
{
    return AptFloat::Create(gAptFuncs.mGetBytesLoaded(0, 3));
}

AptValue *AptLoadVars::sMethod_toString(AptValue *self, int count)
{
    AptString *result = AptString::Create();
    EAStringC text(self->urlEncode());
    result->cpy(text.c_str());
    return result;
}

void AptMathObj::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(sin, APTMISCOBJECTS_CPP, 0x74)
    APT_RELEASE_NATIVE_METHOD(cos, APTMISCOBJECTS_CPP, 0x75)
    APT_RELEASE_NATIVE_METHOD(atan2, APTMISCOBJECTS_CPP, 0x76)
    APT_RELEASE_NATIVE_METHOD(round, APTMISCOBJECTS_CPP, 0x77)
    APT_RELEASE_NATIVE_METHOD(min, APTMISCOBJECTS_CPP, 0x78)
    APT_RELEASE_NATIVE_METHOD(max, APTMISCOBJECTS_CPP, 0x79)
    APT_RELEASE_NATIVE_METHOD(abs, APTMISCOBJECTS_CPP, 0x7b)
    APT_RELEASE_NATIVE_METHOD(acos, APTMISCOBJECTS_CPP, 0x7c)
    APT_RELEASE_NATIVE_METHOD(asin, APTMISCOBJECTS_CPP, 0x7d)
    APT_RELEASE_NATIVE_METHOD(atan, APTMISCOBJECTS_CPP, 0x7e)
    APT_RELEASE_NATIVE_METHOD(ceil, APTMISCOBJECTS_CPP, 0x7f)
    APT_RELEASE_NATIVE_METHOD(exp, APTMISCOBJECTS_CPP, 0x80)
    APT_RELEASE_NATIVE_METHOD(floor, APTMISCOBJECTS_CPP, 0x81)
    APT_RELEASE_NATIVE_METHOD(log, APTMISCOBJECTS_CPP, 0x82)
    APT_RELEASE_NATIVE_METHOD(pow, APTMISCOBJECTS_CPP, 0x83)
    APT_RELEASE_NATIVE_METHOD(random, APTMISCOBJECTS_CPP, 0x84)
    APT_RELEASE_NATIVE_METHOD(sqrt, APTMISCOBJECTS_CPP, 0x85)
    APT_RELEASE_NATIVE_METHOD(tan, APTMISCOBJECTS_CPP, 0x86)
}

AptValue *AptMathObj::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? MathMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1:
            APT_NATIVE_METHOD(sin, APTMISCOBJECTS_CPP, 0xa7)
        case 2:
            APT_NATIVE_METHOD(cos, APTMISCOBJECTS_CPP, 0xab)
        case 3:
            APT_NATIVE_METHOD(atan2, APTMISCOBJECTS_CPP, 0xaf)
        case 4:
            APT_NATIVE_METHOD(round, APTMISCOBJECTS_CPP, 0xb3)
        case 5:
            APT_NATIVE_METHOD(min, APTMISCOBJECTS_CPP, 0xb7)
        case 6:
            APT_NATIVE_METHOD(max, APTMISCOBJECTS_CPP, 0xbb)
        case 7:
            APT_NATIVE_METHOD(abs, APTMISCOBJECTS_CPP, 0xbf)
        case 8:
            APT_NATIVE_METHOD(acos, APTMISCOBJECTS_CPP, 0xc3)
        case 9:
            APT_NATIVE_METHOD(asin, APTMISCOBJECTS_CPP, 0xc7)
        case 10:
            APT_NATIVE_METHOD(atan, APTMISCOBJECTS_CPP, 0xcb)
        case 11:
            APT_NATIVE_METHOD(ceil, APTMISCOBJECTS_CPP, 0xcf)
        case 12:
            APT_NATIVE_METHOD(exp, APTMISCOBJECTS_CPP, 0xd3)
        case 13:
            APT_NATIVE_METHOD(floor, APTMISCOBJECTS_CPP, 0xd7)
        case 14:
            APT_NATIVE_METHOD(log, APTMISCOBJECTS_CPP, 0xdb)
        case 15:
            APT_NATIVE_METHOD(pow, APTMISCOBJECTS_CPP, 0xdf)
        case 16:
            APT_NATIVE_METHOD(random, APTMISCOBJECTS_CPP, 0xe3)
        case 17:
            APT_NATIVE_METHOD(sqrt, APTMISCOBJECTS_CPP, 0xe7)
        case 18:
            APT_NATIVE_METHOD(tan, APTMISCOBJECTS_CPP, 0xeb)
        }
    }
    return 0;
}

AptValue *AptError::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    if (*name == "message") {
        AptString *text = AptString::Create();
        text->cpy(mMessage.c_str());
        return text;
    }
    if (*name == "name") {
        AptString *text = AptString::Create();
        text->cpy(mName.c_str());
        return text;
    }
    if (*name == "toString") {
        APT_NATIVE_METHOD(toString, APTMISCOBJECTS_CPP, 0x4ef)
    }
    return 0;
}

int AptError::objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value)
{
    if (*name == "message") {
        EAStringC text;
        value->toString(text);
        mMessage.Duplicate(text);
        return 1;
    }
    if (*name == "name") {
        EAStringC text;
        value->toString(text);
        mName.Duplicate(text);
        return 1;
    }
    return 0;
}

AptValue *AptError::sMethod_toString(AptValue *self, int count)
{
    AptString *text = AptString::Create();
    EAStringC members = self->urlEncode();
    text->cpy(members.c_str());
    return text;
}

void AptError::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(toString, APTMISCOBJECTS_CPP, 0x52d)
}

AptValue *AptStage::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? StageMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1:
            return gpUndefinedValue;
        case 2: // height
            return AptFloat::Create(gAptFuncs.mGetStageHeight());
        case 3: // width
            return AptFloat::Create(gAptFuncs.mGetStageWidth());
        case 4:
            return gpUndefinedValue;
        case 100:
            return 0;
        case 101:
            break;
        }
    }
    return 0;
}

AptLoadVars::~AptLoadVars()
{
}

AptError::~AptError()
{
}

AptMathObj::~AptMathObj()
{
}

AptKey::~AptKey()
{
}

AptStage::~AptStage()
{
}

AptMovieClip::~AptMovieClip()
{
}
