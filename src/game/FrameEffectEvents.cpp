#include "base/core/TArray.h"
#include "common/ERQuickdata.h"
#include "common/EString.h"
#include "engine/effects/FrameEffectSettings.h"
#include "engine/resource/ERAnim.h"
#include "game/simulator/objectdata/XObjLang.h"

// The full-screen effects that an animation's events turn on and off. An event names a row of
// the effect's quickdata table, and may change some of its values after that.

int AtoI(const char *text);
f32 AtoF(const char *text);

// Wii's names, in an unnamed namespace there.
extern const char *kFrameEffectDisableStr; // 0x49A6E8
extern const char *kNoteValueSeparator;    // 0x49A6EC

// The rows, by the Wii's names; the fields are named by the keys below.
struct FrameEffectsMotionBlurDataElement {
    f32 mColorOffset;              // 0x00
    f32 mPreviousFrameBlendAmount; // 0x04
    int mDownSampleLevel;          // 0x08
    f32 mFadeInTime;               // 0x0c
    f32 mFadeOutTime;              // 0x10
};

struct FrameEffectsBloomDataElement {
    f32 mFrameAmp;               // 0x00
    f32 mBloomThreshold;         // 0x04
    f32 mBloomAmp;               // 0x08
    f32 mBloomFrameBlends[4][2]; // 0x0c
    f32 mFadeInTime;             // 0x2c
    f32 mFadeOutTime;            // 0x30
};

struct FrameEffectsDepthOfFieldDataElement {
    int mDownSampleLevel; // 0x00
    f32 mTintR;           // 0x04
    f32 mTintG;           // 0x08
    f32 mTintB;           // 0x0c
    f32 mBlurFactor;      // 0x10
    f32 mFadeInTime;      // 0x14
    f32 mFadeOutTime;     // 0x18
};

// Wii's name, in an unnamed namespace there. The tokens come in pairs, a key and its value.
void OverrideMotionBlurSettingsFromTokens(FrameEffectsMotionBlurDataElement *settings, const EString *tokens, int count)
{
    for (int i = 0; i < count - 1; i += 2) {
        if (tokens[i].CompareNoCase("colorOffset") == 0)
            settings->mColorOffset = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("previousFrameBlendAmount") == 0)
            settings->mPreviousFrameBlendAmount = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("downSampleLevel") == 0)
            settings->mDownSampleLevel = AtoI(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("fadeInTime") == 0)
            settings->mFadeInTime = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("fadeOutTime") == 0)
            settings->mFadeOutTime = AtoF(tokens[i + 1].c_str());
    }
}

// Wii's name, in an unnamed namespace there. The tokens come in pairs, a key and its value.
void OverrideBloomSettingsFromTokens(FrameEffectsBloomDataElement *settings, const EString *tokens, int count)
{
    for (int i = 0; i < count - 1; i += 2) {
        if (tokens[i].CompareNoCase("frameAmp") == 0)
            settings->mFrameAmp = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomThreshold") == 0)
            settings->mBloomThreshold = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomAmp") == 0)
            settings->mBloomAmp = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends00") == 0)
            settings->mBloomFrameBlends[0][0] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends01") == 0)
            settings->mBloomFrameBlends[0][1] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends10") == 0)
            settings->mBloomFrameBlends[1][0] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends11") == 0)
            settings->mBloomFrameBlends[1][1] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends20") == 0)
            settings->mBloomFrameBlends[2][0] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends21") == 0)
            settings->mBloomFrameBlends[2][1] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends30") == 0)
            settings->mBloomFrameBlends[3][0] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("bloomFrameBlends31") == 0)
            settings->mBloomFrameBlends[3][1] = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("fadeInTime") == 0)
            settings->mFadeInTime = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("fadeOutTime") == 0)
            settings->mFadeOutTime = AtoF(tokens[i + 1].c_str());
    }
}

// Wii's name, in an unnamed namespace there. The tokens come in pairs, a key and its value.
void OverrideDOFSettingsFromTokens(FrameEffectsDepthOfFieldDataElement *settings, const EString *tokens, int count)
{
    for (int i = 0; i < count - 1; i += 2) {
        if (tokens[i].CompareNoCase("downSampleLevel") == 0)
            settings->mDownSampleLevel = AtoI(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("tintR") == 0)
            settings->mTintR = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("tintG") == 0)
            settings->mTintG = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("tintB") == 0)
            settings->mTintB = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("blurFactor") == 0)
            settings->mBlurFactor = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("fadeInTime") == 0)
            settings->mFadeInTime = AtoF(tokens[i + 1].c_str());
        else if (tokens[i].CompareNoCase("fadeOutTime") == 0)
            settings->mFadeOutTime = AtoF(tokens[i + 1].c_str());
    }
}

// Wii's name.
void HandleBloomEvent(const EAnimNote &note, FrameEffectsManager *manager)
{
    if (!manager)
        return;
    ERQuickdata *database = GetObjectFolder()->mDatabase;
    const ERQTable *table = database->GetTable("FrameEffectsBloomDataElement");
    if (!table)
        return;
    Bloom *effect = (Bloom *)manager->BloomObject();
    if (!effect)
        return;
    if (note.mName.CompareNoCase(kFrameEffectDisableStr) == 0) {
        effect->Enable(false);
        return;
    }
    TArray<EString, TArrayDefaultAllocator> tokens;
    int count = note.mName.Tokenize(kNoteValueSeparator, tokens);
    if (count > 0) {
        const void *found = database->GetRow(table, tokens[0].c_str());
        if (found) {
            const FrameEffectsBloomDataElement *row = (const FrameEffectsBloomDataElement *)found;
            FrameEffectsBloomDataElement custom;
            if (count > 1) {
                custom = *row;
                OverrideBloomSettingsFromTokens(&custom, &tokens[1], count - 1);
                row = &custom;
            }
            effect->SetFadeInTime(row->mFadeInTime);
            effect->SetFadeOutTime(row->mFadeOutTime);
            BloomSettings settings;
            settings.mBloomAmp = row->mBloomAmp;
            settings.mBloomThreshold = row->mBloomThreshold;
            settings.mFrameAmp = row->mFrameAmp;
            settings.mFrameBlends[0][0] = row->mBloomFrameBlends[0][0];
            settings.mFrameBlends[0][1] = row->mBloomFrameBlends[0][1];
            settings.mFrameBlends[1][0] = row->mBloomFrameBlends[1][0];
            settings.mFrameBlends[1][1] = row->mBloomFrameBlends[1][1];
            settings.mFrameBlends[2][0] = row->mBloomFrameBlends[2][0];
            // BUG: the third blend's second number is read from its first.
            settings.mFrameBlends[2][1] = row->mBloomFrameBlends[2][0];
            settings.mFrameBlends[3][0] = row->mBloomFrameBlends[3][0];
            settings.mFrameBlends[3][1] = row->mBloomFrameBlends[3][1];
            effect->SetTargetSettings(settings);
            effect->Enable(true);
        }
    }
}

// Wii's name.
void HandleMotionBlurEvent(const EAnimNote &note, FrameEffectsManager *manager)
{
    if (!manager)
        return;
    ERQuickdata *database = GetObjectFolder()->mDatabase;
    const ERQTable *table = database->GetTable("FrameEffectsMotionBlurDataElement");
    if (!table)
        return;
    MotionBlur *effect = (MotionBlur *)manager->MotionBlurObject();
    if (!effect)
        return;
    if (note.mName.CompareNoCase(kFrameEffectDisableStr) == 0) {
        effect->Enable(false);
        return;
    }
    TArray<EString, TArrayDefaultAllocator> tokens;
    int count = note.mName.Tokenize(kNoteValueSeparator, tokens);
    if (count > 0) {
        const void *found = database->GetRow(table, tokens[0].c_str());
        if (found) {
            const FrameEffectsMotionBlurDataElement *row = (const FrameEffectsMotionBlurDataElement *)found;
            FrameEffectsMotionBlurDataElement custom;
            if (count > 1) {
                custom = *row;
                OverrideMotionBlurSettingsFromTokens(&custom, &tokens[1], count - 1);
                row = &custom;
            }
            effect->SetFadeInTime(row->mFadeInTime);
            effect->SetFadeOutTime(row->mFadeOutTime);
            MotionBlurSettings settings;
            settings.mColorOffset = row->mColorOffset;
            settings.mDownSampleLevel = row->mDownSampleLevel;
            settings.mPreviousFrameBlendAmount = row->mPreviousFrameBlendAmount;
            effect->SetTargetSettings(settings);
            effect->Enable(true);
        }
    }
}

// Wii's name.
void HandleDepthOfFieldEvent(const EAnimNote &note, FrameEffectsManager *manager)
{
    if (!manager)
        return;
    ERQuickdata *database = GetObjectFolder()->mDatabase;
    const ERQTable *table = database->GetTable("FrameEffectsDepthOfFieldDataElement");
    if (!table)
        return;
    DepthOfField *effect = (DepthOfField *)manager->DepthOfFieldObject();
    if (!effect)
        return;
    if (note.mName.CompareNoCase(kFrameEffectDisableStr) == 0) {
        effect->Enable(false);
        return;
    }
    TArray<EString, TArrayDefaultAllocator> tokens;
    int count = note.mName.Tokenize(kNoteValueSeparator, tokens);
    if (count > 0) {
        const void *found = database->GetRow(table, tokens[0].c_str());
        if (found) {
            const FrameEffectsDepthOfFieldDataElement *row = (const FrameEffectsDepthOfFieldDataElement *)found;
            FrameEffectsDepthOfFieldDataElement custom;
            if (count > 1) {
                custom = *row;
                OverrideDOFSettingsFromTokens(&custom, &tokens[1], count - 1);
                row = &custom;
            }
            effect->SetFadeInTime(row->mFadeInTime);
            effect->SetFadeOutTime(row->mFadeOutTime);
            DepthOfFieldSettings settings;
            settings.mDownSampleLevel = row->mDownSampleLevel;
            settings.mTint = EVec3(row->mTintR, row->mTintG, row->mTintB);
            settings.mBlurFactor = row->mBlurFactor;
            effect->SetTargetSettings(settings);
            effect->Enable(true);
        }
    }
}
