#include "AptRenderingContext.h"
#include "Apt.h"

AptRenderingContext::AptRenderingContext()
{
    mCXForm.mMul[0] = 1.0f;
    mCXForm.mMul[1] = 1.0f;
    mCXForm.mMul[2] = 1.0f;
    mCXForm.mMul[3] = 1.0f;
    mCXForm.mAdd[0] = 0.0f;
    mCXForm.mAdd[1] = 0.0f;
    mCXForm.mAdd[2] = 0.0f;
    mCXForm.mAdd[3] = 0.0f;
    mMatrix.a = 1.0f;
    mMatrix.b = 0.0f;
    mMatrix.c = 0.0f;
    mMatrix.d = 1.0f;
    mMatrix.tx = 0.0f;
    mMatrix.ty = 0.0f;
    mCXFormDepth = 0;
    mMatrixDepth = 0;
}

void AptRenderingContext::pushColourTransform()
{
    mCXFormStack[mCXFormDepth++] = mCXForm;
}

void AptRenderingContext::popColourTransform()
{
    mCXFormDepth--;
    mCXForm = mCXFormStack[mCXFormDepth];
}

void AptRenderingContext::appendColourTransform(AptCXForm *cxform)
{
    mCXForm.mMul[0] *= cxform->mMul[0];
    mCXForm.mMul[1] *= cxform->mMul[1];
    mCXForm.mMul[2] *= cxform->mMul[2];
    mCXForm.mMul[3] *= cxform->mMul[3];
    mCXForm.mAdd[0] += cxform->mAdd[0];
    mCXForm.mAdd[1] += cxform->mAdd[1];
    mCXForm.mAdd[2] += cxform->mAdd[2];
    mCXForm.mAdd[3] += cxform->mAdd[3];
    gAptFuncs.mSetColourTransform(&mCXForm);
}

void AptRenderingContext::getVertexMatrix(AptMatrix *out)
{
    if (mMatrixDepth > 0)
        *out = mMatrix;
    else
        *out = gIdentityMatrix;
}

void AptRenderingContext::pushVertexMatrix()
{
    mMatrixStack[mMatrixDepth++] = mMatrix;
}

void AptRenderingContext::popVertexMatrix()
{
    mMatrixDepth--;
    mMatrix = mMatrixStack[mMatrixDepth];
    gAptFuncs.mSetVertexMatrix(&mMatrix);
}

void AptRenderingContext::multMatrix(const AptMatrix *a, const AptMatrix *b, AptMatrix *out)
{
    AptMatrix m = *a;
    AptMatrix n = *b;
    out->a = n.a * m.a + n.b * m.c;
    out->b = n.a * m.b + n.b * m.d;
    out->c = n.c * m.a + n.d * m.c;
    out->d = n.c * m.b + n.d * m.d;
    out->tx = n.tx * m.a + n.ty * m.c + m.tx;
    out->ty = n.tx * m.b + n.ty * m.d + m.ty;
}

void AptRenderingContext::appendVertexMatrix(AptMatrix *matrix)
{
    multMatrix(&mMatrix, matrix, &mMatrix);
    gAptFuncs.mSetVertexMatrix(&mMatrix);
}

void AptRenderingContext::expandBoundingRect(AptRect *rect, AptRect *shape)
{
    float x[4], y[4];
    float outX[4], outY[4];
    x[0] = shape->x1;
    y[0] = shape->y1;
    x[1] = shape->x2;
    y[1] = shape->y1;
    x[2] = shape->x2;
    y[2] = shape->y2;
    x[3] = shape->x1;
    y[3] = shape->y2;
    int i;
    for (i = 0; i < 4; i++) {
        outX[i] = mMatrix.a * x[i] + mMatrix.c * y[i] + mMatrix.tx;
        outY[i] = mMatrix.b * x[i] + mMatrix.d * y[i] + mMatrix.ty;
    }
    for (i = 0; i < 4; i++) {
        if (outX[i] < rect->x1)
            rect->x1 = outX[i];
        if (outX[i] > rect->x2)
            rect->x2 = outX[i];
        if (outY[i] < rect->y1)
            rect->y1 = outY[i];
        if (outY[i] > rect->y2)
            rect->y2 = outY[i];
    }
}
