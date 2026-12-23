// Wii: AptInput.cpp, key and controller input: the clips and listeners it is sent to, and the
// focus moving between a menu's buttons. In the game's order.
#define APTANIMATION_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "AptScriptFunctionBase.h"
#include "AptAnimation.h"
#include "_Apt.h"
#include "AptString.h"
#include "Apt.h"
#include "StringPool.h"

#define APTINPUT_CPP APT_SOURCE_DIR "AptInput.cpp"

extern "C" int atoi(const char *text); // 0x47D128

// The C library's character classes (0x509428), as its isdigit macro reads them.
extern "C" const char _ctype_[];
#define isdigit(c) ((_ctype_ + 1)[(int)(c)] & 4)

// Wii: _aInputFlags, a button's events: the event, the StringPool code of its handler and the
// key the handler's Key.getCode sees.
struct AptInputFlag {
    int mEvent; // 0x0
    int mName;  // 0x4
    int mKey;   // 0x8
};
extern AptInputFlag _aInputFlags[7]; // 0x49E788

// Wii: _aListenerEvents, the same for a listener, without a key.
struct AptListenerEvent {
    int mEvent; // 0x0
    int mName;  // 0x4
};
extern AptListenerEvent _aListenerEvents[6]; // 0x49E7E0

int _getCharacterGridPosition(const EAStringC &name, int *x, int *y);                // 0x395DD0
float _getButtonScore(AptInputType type, int fromX, int fromY, int x, int y);        // 0x395EF0
AptCIH *_getBestButton(AptInputType type, AptCIH *parent, AptCIH *from);              // 0x396020

#ifdef NON_MATCHING
// 69 of 72 words aligned: the game pads the two loops to seven instructions.
// Matches with the tools Apt was built with: GNU as, and -mvu0-use-vf0-vf31 for the compiler.
// A button that takes part in moving the focus has its place in its name, "..._<x>_<y>".
int _getCharacterGridPosition(const EAStringC &name, int *x, int *y)
{
    if (name.IsEmpty())
        return 0;
    const char *text = name.c_str() + (name.Size() - 1);
    if (!isdigit(*text))
        return 0;
    while (isdigit(*text))
        text--;
    if (y)
        *y = atoi(text + 1);
    if (*text-- != '_')
        return 0;
    if (!isdigit(*text))
        return 0;
    while (isdigit(*text))
        text--;
    if (x)
        *x = atoi(text + 1);
    return 1;
}
#endif

#ifdef NON_MATCHING
// 75 of 75 words aligned (ours has 79): the game has no nop between the two mtc1.
// Matches with the tools Apt was built with: GNU as, and -mvu0-use-vf0-vf31 for the compiler.
// How far a button is from another in the direction of the key; the lowest wins, and -1 is on
// the wrong side.
float _getButtonScore(AptInputType type, int fromX, int fromY, int x, int y)
{
    int dy = y - fromY;
    int dx = x - fromX;
    switch (type) {
    case AptInputType_Up:
        if (dy >= 0)
            return -1.0f;
        return abs(dy) + abs(dx) * 10.0f;
    case AptInputType_Down:
        if (dy <= 0)
            return -1.0f;
        return abs(dy) + abs(dx) * 10.0f;
    case AptInputType_Left:
        if (dx >= 0)
            return -1.0f;
        return abs(dx) + abs(dy) * 10.0f;
    case AptInputType_Right:
        if (dx <= 0)
            return -1.0f;
        return abs(dx) + abs(dy) * 10.0f;
    }
    return -1.0f;
}
#endif

#ifdef NON_MATCHING
// 149 of 157 words aligned: three pairs of instructions around the calls are in the other order.
// Matches with the tools Apt was built with: GNU as, and -mvu0-use-vf0-vf31 for the compiler.
AptCIH *_getBestButton(AptInputType type, AptCIH *parent, AptCIH *from)
{
    if (!parent)
        return 0;
    AptCIH *best = 0;
    float bestScore = 1.0e9f;
    int fromX = 0;
    int fromY = 0;
    if (from)
        _getCharacterGridPosition(from->mName, &fromX, &fromY);
    for (AptHashItem *item = parent->mCharacterInst->GetNativeHash()->GetFirstItem(); item;
         item = parent->mCharacterInst->GetNativeHash()->GetNextItem(item)) {
        AptValue *value = item->mValue;
        if (!value->isCIH(false))
            continue;
        AptCIH *cih = value->c_cih(false);
        if (from == cih)
            continue;
        if (!cih->isSpriteInstBase(false) && !cih->isButtonInst(false))
            continue;
        int x, y;
        if (!_getCharacterGridPosition(item->mKey, &x, &y))
            continue;
        if (gpPool->isInputMasked(cih))
            continue;
        if (!from) {
            best = cih;
            break;
        }
        float score = _getButtonScore(type, fromX, fromY, x, y);
        if (score >= 0.0f && score < bestScore) {
            best = cih;
            bestScore = score;
        }
    }
    if (best) {
        if (best->isSpriteInst(false))
            return _getBestButton(type, best, 0);
        return best;
    }
    return _getBestButton(type, parent->mParent, parent);
}
#endif

// From the conditions a button's actions are stored with to the clip events.
int _ActionConditionFlagToActionEventFlags(int conditions)
{
    int events = 0;
    if (conditions & 0x8)
        events |= 0x800;
    if (conditions & 0x4)
        events |= 0x400;
    if (conditions & 0x40)
        events |= 0x1000;
    if (conditions & 0x1)
        events |= 0x2000;
    if (conditions & 0x2)
        events |= 0x4000;
    if (conditions & 0x20)
        events |= 0x8000;
    if (conditions & 0x10)
        events |= 0x10000;
    return events;
}

#define PLAY_SOUND(sound)                                        \
    if (sound)                                                   \
    gAptFuncs.mStartSound((sound)->mSound, 0)

// Runs what a button does for a change of state: its actions, its handler and its sound.
void AptAnimationPoolData::_doButtonActions(AptCIH *button, int conditions)
{
    AptCharacter *character = button->mCharacterInst->mCharacter;
    for (int i = 0; i < character->mButton.mActionCount; i++) {
        if (character->mButton.mActions[i].mConditions & conditions)
            addActionBack((AptActionBlock *)&character->mButton.mActions[i].mStream, button->mParent);
    }

    int events = _ActionConditionFlagToActionEventFlags(conditions);
    if (button->GetNativeHashVirtual()->HasEventHandler(events)) {
        for (int i = 0; i < 7; i++) {
            if (events & _aInputFlags[i].mEvent) {
                AptValue *function = button->getNativeHash()->Lookup(StringPool::GetString(_aInputFlags[i].mName));
                if (function)
                    gpPool->addFunctionFront(button, function, 0, (_aInputFlags[i].mKey & 0x7F) << 10 | 5);
            }
        }
    }

    if (character->mButton.mSounds) {
        switch (conditions) {
        case 2:
            PLAY_SOUND(character->mButton.mSounds[0]);
            break;
        case 1:
            PLAY_SOUND(character->mButton.mSounds[1]);
            break;
        case 4:
            PLAY_SOUND(character->mButton.mSounds[2]);
            break;
        case 8:
            PLAY_SOUND(character->mButton.mSounds[3]);
            break;
        }
    }
    runActions();
}

// Keeps the button with the focus if it is still a menu's; otherwise the first that is gets it.
void AptAnimationPoolData::setValidFocusButton()
{
    int x, y;
    if (mFocusButton && _getCharacterGridPosition(mFocusButton->mName, &x, &y))
        return;
    if (mFocusButton) {
        mFocusButton->gotoState(1);
        _doButtonActions(mFocusButton, 2);
    }
    if (mFocusButton)
        mFocusButton->Release(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x168);
    mFocusButton = 0;
    int count = 0;
    for (int i = 0; i < mButtonSet.capacity(); i++) {
        if (count == mButtonSet.mCount)
            break;
        if (mButtonSet.mValues[i]) {
            if (!mButtonSet.mValues[i]->mName.IsEmpty()
                && _getCharacterGridPosition(mButtonSet.mValues[i]->mName, &x, &y)) {
                mFocusButton = mButtonSet.mValues[i];
                mFocusButton->AddRef(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x179);
                break;
            }
            count++;
        }
    }
    if (mFocusButton) {
        mFocusButton->gotoState(2);
        _doButtonActions(mFocusButton, 1);
    }
}

#ifdef NON_MATCHING
// 130 of 181 words aligned (ours has 177): the game takes four more values out of the first loop.
// Matches with the tools Apt was built with: GNU as, and -mvu0-use-vf0-vf31 for the compiler.
// Sends the input to the clips with key handlers and, when none of them takes it, a key to the
// button whose action waits for it.
void AptAnimationPoolData::ProcessInputSet(AptInputType type, AptInputState state, unsigned int input,
                                           AptInputController controller, bool first)
{
    int handled = 0;
    int count = 0;
    for (int i = 0; i < mInputSet.capacity(); i++) {
        if (count == mInputSet.mCount)
            break;
        AptCIH *cih = mInputSet.mValues[i];
        if (cih && !gpPool->isInputMasked(cih)) {
            switch (state) {
            case AptInputState_Pressed:
                if (((input & 3) == 1 && input >> 17 == 502) || input >> 17 == 501) {
                    cih->queueClipEvents(0x40, input, 0);
                } else if ((input & 3) == 1) {
                    cih->queueClipEvents(0x40, input, 0);
                    if (!handled)
                        handled = cih->queueClipEvents(0x20000, input, 1);
                }
                break;
            case AptInputState_Released:
                if ((input & 3) == 1)
                    cih->queueClipEvents(0x80, input, 0);
                break;
            }
            count++;
        }
    }

    if (state == AptInputState_Pressed && mButtonSet.mCount && !handled) {
        count = 0;
        for (int i = 0; i < mButtonSet.capacity(); i++) {
            if (count == mButtonSet.mCount)
                break;
            AptCIH *button = mButtonSet.mValues[i];
            if (button && !gpPool->isInputMasked(button)) {
                AptCharacter *character = button->mCharacterInst->mCharacter;
                for (int j = 0; j < character->mButton.mActionCount; j++) {
                    if ((button->mCharacterInst->mCharacter->mButton.mActions[j].mConditions & 0xFE00)
                        && type == (character->mButton.mActions[j].mConditions & 0xFE00) >> 9) {
                        addActionBack((AptActionBlock *)&character->mButton.mActions[j].mStream, button->mParent);
                        return;
                    }
                }
                count++;
            }
        }
    }
}
#endif

void AptAnimationPoolData::ProcessListenerEvents(AptInputType type, AptInputState state, unsigned int input,
                                                 AptInputController controller)
{
    int count = 0; // before the test, which decides the registers
    if (state != AptInputState_Pressed && state != AptInputState_Released)
        return;
    for (int i = 0; i < mKeyListeners.capacity(); i++) {
        if (count == mKeyListeners.mCount)
            break;
        if (mKeyListeners.mValues[i]) {
            switch (state) {
            case AptInputState_Pressed:
                AddListenerToQueue(mKeyListeners.mValues[i], 0x40, input);
                break;
            case AptInputState_Released:
                AddListenerToQueue(mKeyListeners.mValues[i], 0x80, input);
                break;
            }
            count++;
        }
    }
}

// Queues the listener's handlers for the event.
void AptAnimationPoolData::AddListenerToQueue(AptValue *listener, int event, unsigned int input)
{
    if (listener->isCIH(false) && !listener->c_cih(false)->HasEvent(event))
        return;
    AptNativeHash *hash = listener->GetNativeHashVirtual();
    if (!listener->isCIH(false) && !hash->HasEventHandler(event)) {
        if (hash->mProto && !hash->mProto->GetNativeHashVirtual()->HasEventHandler(event))
            return;
    }
    for (int i = 0; i < 6; i++) {
        if (_aListenerEvents[i].mEvent & event) {
            AptValue *value = listener->findChild(StringPool::GetString(_aListenerEvents[i].mName), 0);
            if (value && value->getIsDefined() && value->isScriptFunction()) {
                AptScriptFunctionBase *function = value->c_scriptfunction();
                AptCIH *cih = function->mCIH;
                if (cih != listener) {
                    function = function->Duplicate((AptCIH *)listener);
                    function->mParentAnim->decZombieCount();
                    function->mParentAnim->Release(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x4AA);
                    function->mParentAnim = cih;
                    cih->mZombieCount++;
                    function->mParentAnim->AddRef(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x4AF);
                    function->setGCRoot(1);
                }
                gpPool->addFunctionBack((AptCIH *)listener, function, function->GetNumArguments(), input);
            }
        }
    }
}

// A direction key when the button with the focus says where the focus goes from it: _up, _down,
// _left and _right name another button or are functions, which return one or have done it all.
bool AptAnimationPoolData::HandleFocusButton(AptInputType type, AptInputState state, AptCIH **target)
{
    *target = 0;
    if (!mFocusButton)
        return false;
    if (state != AptInputState_Pressed)
        return false;
    const EAStringC *name;
    switch (type) {
    case AptInputType_Up:
        name = StringPool::GetString(0x13);
        break;
    case AptInputType_Down:
        name = StringPool::GetString(3);
        break;
    case AptInputType_Left:
        name = StringPool::GetString(0xA);
        break;
    case AptInputType_Right:
        name = StringPool::GetString(0xD);
        break;
    default:
        return false;
    }
    AptCIH *parent = mFocusButton->mParent;
    AptValue *value = parent->getCharacterInst()->GetNativeHash()->Lookup(name);
    if (!value)
        return false;
    if (value->isString()) {
        EAStringC rest;
        AptValue *object;
        AptActionInterpreter::getContext(parent, 0, value->c_string()->GetInternalString(), &object, rest);
        if (object) {
            AptCIH *cih = object->c_cih(false);
            if (rest.Size() == 0 && (cih->isButtonInst(false) || cih->isSpriteInstBase(false))) {
                *target = cih;
            } else if ((int)rest.Size() > 0 && cih->isSpriteInstBase(false)) {
                AptValue *child = cih->mCharacterInst->GetNativeHash()->Lookup(&rest);
                if (child)
                    value = child;
            }
        }
    }
    if (value->isScriptFunction()) {
        AptActionSetup setup;
        void *base = gAptActionInterpreter.PrepareForExecution(&setup);
        gAptActionInterpreter.callFunction(parent, value, 0);
        gAptActionInterpreter.CleanupAfterExecution(base, &setup);
        value = gAptActionInterpreter.stackAt(0);
        if (value->isCIH(false)) {
            value->AddRef(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x515);
            gAptActionInterpreter.stackPop();
        } else {
            gAptActionInterpreter.stackPop();
            return true;
        }
    } else {
        value->AddRef(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x521);
    }
    if ((value->c_cih(false)->isButtonInst(false) || value->c_cih(false)->isSpriteInstBase(false))
        && !gpPool->isInputMasked(value->c_cih(false)))
        *target = value->c_cih(false);
    value->Release(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x529);
    return false;
}

// Moves the focus one button on for a direction key, or to target.
void AptAnimationPoolData::HandleAutoNav(AptCIH *target, AptInputType type, AptInputState state)
{
    switch (type) {
    case AptInputType_Left:
    case AptInputType_Right:
    case AptInputType_Up:
    case AptInputType_Down:
        if (!field_0x68 && state == AptInputState_Pressed) {
            setValidFocusButton();
            if (mFocusButton) {
                if (!target)
                    target = _getBestButton(type, mFocusButton->mParent, mFocusButton);
                else if (target->isSpriteInstBase(false))
                    target = _getBestButton(type, target, 0);
                if (target) {
                    mFocusButton->gotoState(1);
                    target->gotoState(2);
                    _doButtonActions(mFocusButton, 2);
                    _doButtonActions(target, 1);
                    if (mFocusButton)
                        mFocusButton->Release(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x56B);
                    mFocusButton = target;
                    if (mFocusButton)
                        mFocusButton->AddRef(__PRETTY_FUNCTION__, APTINPUT_CPP, 0x56D);
                }
            }
        }
        break;
    }
}

// An input is packed: two bits, eight of the controller, seven of the state and the type.
void AptAnimationPoolData::ProcessAptInput(unsigned int input, bool first)
{
    AptInputType type = (AptInputType)(input >> 17);
    AptInputState state = (AptInputState)(input >> 10 & 0x7F);
    AptInputController controller = (AptInputController)(input >> 2 & 0xFF);
    AptCIH *target = 0;
    ProcessInputSet(type, state, input, controller, first);
    ProcessListenerEvents(type, state, input, controller);
    if (!HandleFocusButton(type, state, &target))
        HandleAutoNav(target, type, state);
}

void AptAnimationPoolData::ProcessInputs()
{
    for (int i = 0; i < mInputCount; i++)
        ProcessAptInput(mInputs[i], i == 0);
    mInputCount = 0;
}
