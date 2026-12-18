#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/ERMovie.h"
#include "engine/graphics/EGraphics.h"

ERMovie::ERMovie(EFile *file, u32 start, u32 size, u32 bufferSize)
    : mFile(file), mStart(start), mLength(size), mBufferSize(bufferSize), mMovie(0)
{
    mMovie = _pGfx->CreateMovie();
    if (!mMovie->Open(file, start, size, bufferSize)) {
        _pGfx->Destroy(mMovie);
        mMovie = 0;
    }
}

ERMovie::~ERMovie()
{
    if (mMovie) {
        _pGfx->Destroy(mMovie);
        mMovie = 0;
    }
}

void ERMovie::Start(int x, int y)
{
    if (mMovie)
        mMovie->Start(x, y);
}

void ERMovie::Stop()
{
    if (mMovie)
        mMovie->Stop();
}

void ERMovie::Update()
{
    if (mMovie)
        mMovie->Update();
}

bool ERMovie::IsFinished()
{
    bool finished = false;
    if (!mMovie || mMovie->IsFinished())
        finished = true;
    return finished;
}
