#ifndef GAME_ANIMATION_ANIMATORFACTORY_H
#define GAME_ANIMATION_ANIMATORFACTORY_H

class PersonAnimator;

// Wii: AnimatorFactory. Only what cXPerson::Initialize calls. The types' names are ours.
class AnimatorFactory {
public:
    enum AnimatorType { kMale = 0, kFemale = 1, kChimp = 5, kBoar = 6 };
    static AnimatorFactory *GetSingleton();             // 0x121820  Wii's names, both
    PersonAnimator *CreateAnimator(AnimatorType type);  // 0x110880
};

#endif
