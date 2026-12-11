//+ rouz edit (Claude)
// Immediate mode 2D vertices and draw for the sprites, formerly Sprite2d_native.cpp
#include "common.h"
#include "Sprite2d_backend.h"
#include "RenderBuffer.h"

static RwIm2DVertex sprite2dVertices[8];

void *Sprite2d_HostVertices(void)
{
	return sprite2dVertices;
}
void *Sprite2d_HostTempVertices(void)
{
	return TempVertexBuffer.im2d;
}
void Sprite2d_HostIndexedDraw(int32_t kind, void *vertices, int32_t count, uint16_t *indices, int32_t indexCount)
{
	RwIm2DRenderIndexedPrimitive(kind, (RwIm2DVertex *)vertices, count, indices, indexCount);
}
int32_t Sprite2d_HostConstant(int32_t identity)
{
	// Translate the SDK identities, every draw and state choice stays with the caller
	switch(identity){
	case SPRITE2D_CONST_rwBLENDINVSRCALPHA: return rwBLENDINVSRCALPHA;
	case SPRITE2D_CONST_rwBLENDSRCALPHA: return rwBLENDSRCALPHA;
	case SPRITE2D_CONST_rwFILTERLINEAR: return rwFILTERLINEAR;
	case SPRITE2D_CONST_rwPRIMTYPETRIFAN: return rwPRIMTYPETRIFAN;
	case SPRITE2D_CONST_rwPRIMTYPETRILIST: return rwPRIMTYPETRILIST;
	case SPRITE2D_CONST_rwRENDERSTATEDESTBLEND: return rwRENDERSTATEDESTBLEND;
	case SPRITE2D_CONST_rwRENDERSTATESHADEMODE: return rwRENDERSTATESHADEMODE;
	case SPRITE2D_CONST_rwRENDERSTATESRCBLEND: return rwRENDERSTATESRCBLEND;
	case SPRITE2D_CONST_rwRENDERSTATETEXTUREFILTER: return rwRENDERSTATETEXTUREFILTER;
	case SPRITE2D_CONST_rwRENDERSTATETEXTURERASTER: return rwRENDERSTATETEXTURERASTER;
	case SPRITE2D_CONST_rwRENDERSTATEVERTEXALPHAENABLE: return rwRENDERSTATEVERTEXALPHAENABLE;
	case SPRITE2D_CONST_rwRENDERSTATEZTESTENABLE: return rwRENDERSTATEZTESTENABLE;
	case SPRITE2D_CONST_rwRENDERSTATEZWRITEENABLE: return rwRENDERSTATEZWRITEENABLE;
	case SPRITE2D_CONST_rwSHADEMODEFLAT: return rwSHADEMODEFLAT;
	case SPRITE2D_CONST_rwSHADEMODEGOURAUD: return rwSHADEMODEGOURAUD;
	}
	return 0;
}
//- rouz edit (Claude)
