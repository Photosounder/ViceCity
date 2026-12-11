//+ rouz edit (Claude)
// The shared temporary vertices and their immediate mode draw, formerly RenderBuffer.cpp
#include "common.h"
#include "RenderBuffer_backend.h"

VertexBufferUnion TempVertexBuffer;

void *RenderBuffer_BackendVertex(int32_t index)
{
	return &TempBufferRenderVertices[index];
}
void RenderBuffer_BackendWriteVertex(void *output, int32_t index)
{
	*(RwIm3DVertex **)output = &TempBufferRenderVertices[index];
}
bool RenderBuffer_BackendTransform(int32_t vertices)
{
	return RwIm3DTransform(TempBufferRenderVertices, vertices, NULL, rwIM3D_VERTEXUV) != NULL;
}
void RenderBuffer_BackendRenderIndexed(int32_t indices)
{
	RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, indices);
}
void RenderBuffer_BackendEnd(void)
{
	RwIm3DEnd();
}
//- rouz edit (Claude)
