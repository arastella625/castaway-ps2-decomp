// Part of AptValue.cpp on Wii. Kept apart because the rebuild can't link two jump tables from one
// file here (AptValue::CanCreateScriptObject has the other).
#include "AptValue.h"
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptScriptFunctionBase.h"
#include "AptCIH.h"
#include "AptGlobal.h"
#include "AptObject.h"
#include "_Apt.h"
#include "Apt.h"
#include "common/StringFunctions.h"

// The special names (ObjectIndex) first, then the members of the object and of its prototypes,
// then the game's additions to _global and _global itself.
// NON_MATCHING: 23 of 405 words differ: the first two comparisons of "this" branch the other way
// round, each with its return block beside it. With "if (value) return value;" at the end those
// match, and the block that returns super's prototype moves to the end of the function instead.
// Tried: both operand orders, returning the other of the two equal values, the last lookups as a
// variable, as ?: and as if/else, while loops (they rotate; the game's test at the top).
#ifdef NON_MATCHING
AptValue *AptValue::findChild(const EAStringC *name, AptValue *start)
{
    AptValue *object = start ? start : this;
    const AptMemberName *member = ObjectIndex::in_word_set(name->c_str(), name->Size());
    if (member) {
        switch (member->mCode) {
        case 2: { // this
            object = gAptActionInterpreter.mContexts.top();
            if (object == this)
                return this;
            if (gAptActionInterpreter.mThisStack.size() > 0 &&
                !gAptActionInterpreter.mThisStack.top()->isUndefined()) {
                AptValue *self = gAptActionInterpreter.mThisStack.top();
                if (object == self)
                    return self;
                AptNativeHash *hash = self->GetNativeHashVirtual();
                for (;;) {
                    if (!hash)
                        goto notSelf;
                    AptValue *proto = hash->Get__Proto__();
                    if (!proto)
                        goto notSelf;
                    if (proto == object)
                        return self;
                    hash = proto->GetNativeHashVirtual();
                }
            }
        notSelf:
            AptNativeHash *hash = GetNativeHashVirtual();
            for (;;) {
                if (!hash)
                    goto notThis;
                AptValue *proto = hash->Get__Proto__();
                if (!proto)
                    goto notThis;
                if (proto == object)
                    return this;
                hash = proto->GetNativeHashVirtual();
            }
        notThis:
            return gAptActionInterpreter.mContexts.top();
        }
        case 3: // _root
            if (!object->isCIH(false)) {
                AptCIH *cih = gAptActionInterpreter.mFunction->mParentAnim;
                if (cih && cih->isCIH(false)) {
                    while (cih->mParent)
                        cih = cih->mParent;
                    return cih;
                }
                return _AptGetAnimationAtLevel(0);
            }
            if (object->isCIH(false)) {
                AptCIH *cih = object->c_cih(false);
                while (cih->mParent)
                    cih = cih->mParent;
                return cih;
            }
            break;
        case 19: // _global
            return gpGlobalGlobalObject;
        case 4: // Key
            return gpGlobalKeyObject;
        case 20: // Mouse
            return gpUndefinedValue;
        case 5: // Math
            return gpGlobalMathObject;
        case 36: // String
            return gpGlobalStringObject;
        case 37: // Stage
            return gpGlobalStageObject;
        case 17: // extern
            return gpExternValue;
        case 18: { // super
            object = gAptActionInterpreter.mContexts.top();
            AptNativeHash *hash = object->GetNativeHashVirtual();
            if (hash) {
                AptValue *proto = hash->Get__Proto__();
                if (proto) {
                    if (object != this && object->isMCInParentChain() && !object->isCIH(false)) {
                        if (object->isObject() && object->c_object()->getInMainInst()) {
                            hash = proto->GetNativeHashVirtual();
                            if (hash) {
                                proto = hash->Get__Proto__();
                                if (proto)
                                    return proto;
                            }
                        }
                        return proto;
                    }
                    if (object->isPrototype())
                        return proto;
                    if (proto->isPrototype() && proto->c_prototype()->mSuperConstructor) {
                        if (gAptActionInterpreter.mThisStack.size() > 0 &&
                            gAptActionInterpreter.mThisStack.top() == object) {
                            if (object->isCIH(false)) {
                                if (!object->c_cih(false)->IsInCtor())
                                    return proto->GetNativeHashVirtual()->Get__Proto__();
                            } else if (object->isObject() && object->getHasClass()) {
                                return proto->GetNativeHashVirtual()->Get__Proto__();
                            }
                        }
                        return proto;
                    }
                    hash = proto->GetNativeHashVirtual();
                    if (hash) {
                        proto = hash->Get__Proto__();
                        if (proto)
                            return proto;
                    }
                }
            }
            return gpUndefinedValue;
        }
        case 16: // _parent
            if (object->isCIH(false))
                return object->c_cih(false)->mParent;
            break;
        case 1: // _target
            return 0;
        case 6: // _level0 to _level24
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
            return _AptGetAnimationAtLevel(atoi(name->c_str() + 6));
        }
        return 0;
    }
    if (object->isUndefined())
        return 0;
    AptNativeHash *hash = object->GetNativeHashVirtual();
    if (!hash && object->isCIH(false) && object->c_cih(false)->isButtonInst(false))
        hash = object->c_cih(false)->getNativeHash();
    for (;;) {
        if (!hash)
            goto notFound;
        AptValue *value = hash->Lookup(name);
        if (value)
            return value;
        AptValue *proto = hash->Get__Proto__();
        if (!proto)
            goto notFound;
        hash = proto->GetNativeHashVirtual();
    }
notFound:
    AptValue *value = gpGlobalExtensionObject->Lookup(name);
    if (!value)
        value = gpGlobalGlobalObject->Lookup(name);
    return value;
}
#endif
