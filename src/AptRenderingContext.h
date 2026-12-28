#ifndef APTRENDERINGCONTEXT_H
#define APTRENDERINGCONTEXT_H

#include "AptCharacterInst.h"

// Wii: AptRenderingContext, the transforms drawing goes through: the current colour transform
// and matrix, and a stack of each. The game is told of every change.
class AptRenderingContext {
public:
    AptCXForm mCXForm;           // 0x000
    AptMatrix mMatrix;           // 0x020
    AptCXForm mCXFormStack[16];  // 0x038
    AptMatrix mMatrixStack[16];  // 0x238
    int mCXFormDepth;            // 0x3B8
    int mMatrixDepth;            // 0x3BC

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size)
    {
        gpNonGCPoolManager->Deallocate(block, size);
    }
    AptRenderingContext();                         // 0x3A3970
    void pushColourTransform();                    // 0x3A39C0
    void popColourTransform();                     // 0x3A3A18
    void appendColourTransform(AptCXForm *cxform); // 0x3A3A78
    void getVertexMatrix(AptMatrix *out);          // 0x3A3B20
    void pushVertexMatrix();                       // 0x3A3BA0
    void popVertexMatrix();                        // 0x3A3BF0
    // out = a applied after b; it may be either of them.
    static void multMatrix(const AptMatrix *a, const AptMatrix *b, AptMatrix *out); // 0x3A3C60
    void appendVertexMatrix(AptMatrix *matrix);    // 0x3A3D68
    // Grows rect to hold shape, as the current matrix places it.
    void expandBoundingRect(AptRect *rect, AptRect *shape); // 0x3A3DA8
};
// Wii: gpRenderingContext, the context bounding boxes are measured in.
extern AptRenderingContext *gpRenderingContext; // 0x52ABFC

extern AptMatrix gIdentityMatrix; // 0x52AB90
extern AptCXForm gIdentityCXForm; // 0x52ABA8

#endif
