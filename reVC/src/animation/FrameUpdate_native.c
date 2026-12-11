//+ rouz edit (Claude)
// RenderWare matrix and pose access for the frame update callbacks, formerly FrameUpdate_native.cpp
#include "common.h"
#include <rphanim.h>
#include "Vector.h"
#include "Vector2D.h"
#include "AnimBlendFrameData.h"
#include "AnimBlendClumpData.h"
#include "FrameUpdate_backend.h"

void *FrameUpdate_HostFrameMatrix(AnimBlendFrameData *frame)
{
	return RwFrameGetMatrix((RwFrame *)frame->frame);
}
void FrameUpdate_HostMatrixIdentity(void *matrix)
{
	RwMatrixSetIdentity((RwMatrix *)matrix);
}
void FrameUpdate_HostMatrixUpdate(void *matrix)
{
	RwMatrixUpdate((RwMatrix *)matrix);
}
QuaternionMatrixOut FrameUpdate_HostMatrixRotation(void *matrix)
{
	// The right, up and at axes of the live matrix
	RwMatrix *value = (RwMatrix *)matrix;
	QuaternionMatrixOut out = {
		{ &value->right.x, &value->right.y, &value->right.z },
		{ &value->up.x, &value->up.y, &value->up.z },
		{ &value->at.x, &value->at.y, &value->at.z } };

	return out;
}
KeyFrameVectorOut FrameUpdate_HostMatrixPosition(void *matrix)
{
	RwMatrix *value = (RwMatrix *)matrix;
	KeyFrameVectorOut out = { &value->pos.x, &value->pos.y, &value->pos.z };

	return out;
}
FrameUpdateQuaternionOut FrameUpdate_HostPoseRotation(void *pose)
{
	RpHAnimStdInterpFrame *value = (RpHAnimStdInterpFrame *)pose;
	FrameUpdateQuaternionOut out = { &value->q.imag.x, &value->q.imag.y, &value->q.imag.z, &value->q.real };

	return out;
}
KeyFrameVectorOut FrameUpdate_HostPoseTranslation(void *pose)
{
	RpHAnimStdInterpFrame *value = (RpHAnimStdInterpFrame *)pose;
	KeyFrameVectorOut out = { &value->t.x, &value->t.y, &value->t.z };

	return out;
}
FrameUpdateVector2Out FrameUpdate_HostVelocity2d(CAnimBlendClumpData *owner)
{
	FrameUpdateVector2Out out = { &owner->velocity2d->x, &owner->velocity2d->y };

	return out;
}
KeyFrameVectorOut FrameUpdate_HostVelocity3d(CAnimBlendClumpData *owner)
{
	KeyFrameVectorOut out = { &owner->velocity3d->x, &owner->velocity3d->y, &owner->velocity3d->z };

	return out;
}
//- rouz edit (Claude)
