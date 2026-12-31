#ifndef GAME_APTLINE_H
#define GAME_APTLINE_H

#pragma interface

#include "game/AptWord.h"

class AptParagraph;

// Wii: AptLine, one line of a paragraph and its words, which it owns. Names ours but for the
// functions'.
class AptLine {
public:
    AptLine *mNext;           // 0x0
    AptWord *mWords;          // 0x4
    AptParagraph *mParagraph; // 0x8  AddLine sets it
    // vptr                      0xc

    AptLine() : mNext(0), mWords(0) {}
    virtual ~AptLine()
    {
        AptWord *word = mWords;
        if (word) {
            while (word) {
                AptWord *next = word->mNext;
                delete word;
                word = next;
            }
        }
    }
    // Wii's names, both functions there. UnlinkWord returns the word it took out, or null.
    void AddWord(AptWord *word)
    {
        if (!mWords) {
            mWords = word;
        } else {
            AptWord *last = mWords;
            while (last->mNext)
                last = last->mNext;
            last->mNext = word;
        }
        word->mLine = this;
    }
    AptWord *UnlinkWord(const AptWord *word)
    {
        AptWord *before = 0;
        AptWord *found = mWords;
        while (found && found != word) {
            before = found;
            found = found->mNext;
        }
        if (found) {
            if (before)
                before->mNext = found->mNext;
            else
                mWords = found->mNext;
        }
        return found;
    }
    void Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add) const
    {
        if (mWords) {
            AptWord *word = mWords;
            while (word) {
                AptWord *next = word->mNext;
                word->Draw(rc, matrix, multiply, add);
                word = next;
            }
        }
    }
};
STATIC_ASSERT(AptLine_size, sizeof(AptLine) == 0x10);

#endif
