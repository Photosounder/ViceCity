//+ rouz edit (Claude)
// CMatrix's RenderWare attachment and the compressed matrices, in C
#include "common.h"
#include <string.h>
#include "Matrix.h"
#include "MatrixMath.h"
#include "VectorMath.h"

#define RWM(m) ((RwMatrix*)(m))

void
Matrix_Update(CMatrix *matrix)
{
	// Copy the attached RenderWare matrix's rows into ours
	RwMatrix *a = RWM(matrix->m_attachment);
	matrix->rx = a->right.x; matrix->ry = a->right.y; matrix->rz = a->right.z;
	matrix->fx = a->up.x;    matrix->fy = a->up.y;    matrix->fz = a->up.z;
	matrix->ux = a->at.x;    matrix->uy = a->at.y;    matrix->uz = a->at.z;
	matrix->px = a->pos.x;   matrix->py = a->pos.y;   matrix->pz = a->pos.z;
}

void
Matrix_CopyToRwMatrix(const CMatrix *matrix, void *rwMatrix)
{
	RwMatrix *m = RWM(rwMatrix);
	m->right.x = matrix->rx; m->right.y = matrix->ry; m->right.z = matrix->rz;
	m->up.x    = matrix->fx; m->up.y    = matrix->fy; m->up.z    = matrix->fz;
	m->at.x    = matrix->ux; m->at.y    = matrix->uy; m->at.z    = matrix->uz;
	m->pos.x   = matrix->px; m->pos.y   = matrix->py; m->pos.z   = matrix->pz;
	RwMatrixUpdate(m);
}

void
Matrix_UpdateRW(CMatrix *matrix)
{
	if (matrix->m_attachment)
		Matrix_CopyToRwMatrix(matrix, matrix->m_attachment);
}

void
Matrix_Attach(CMatrix *matrix, void *rwMatrix, bool owner)
{
#ifdef FIX_BUGS
	if (matrix->m_attachment && matrix->m_hasRwMatrix)
#else
	if (matrix->m_hasRwMatrix && matrix->m_attachment)
#endif
		RwMatrixDestroy(RWM(matrix->m_attachment));
	matrix->m_attachment = rwMatrix;
	matrix->m_hasRwMatrix = owner;
	Matrix_Update(matrix);
}

void
Matrix_AttachRW(CMatrix *matrix, void *rwMatrix, bool owner)
{
	if (matrix->m_hasRwMatrix && matrix->m_attachment)
		RwMatrixDestroy(RWM(matrix->m_attachment));
	matrix->m_attachment = rwMatrix;
	matrix->m_hasRwMatrix = owner;
	Matrix_UpdateRW(matrix);
}

void
Matrix_Detach(CMatrix *matrix)
{
	if (matrix->m_hasRwMatrix && matrix->m_attachment)
		RwMatrixDestroy(RWM(matrix->m_attachment));
	matrix->m_attachment = NULL;
}

void
Matrix_Destruct(CMatrix *matrix)
{
	// Free an owned RenderWare matrix
	if (matrix->m_hasRwMatrix && matrix->m_attachment)
		RwMatrixDestroy(RWM(matrix->m_attachment));
}

void
Matrix_Assign(CMatrix *matrix, const CMatrix *rhs)
{
	memcpy(matrix, rhs, sizeof(matrix->f));
	if (matrix->m_attachment)
		Matrix_UpdateRW(matrix);
}

void
CompressedMatrix_CompressFromFullMatrix(CCompressedMatrixData *self, const CMatrix *other)
{
	self->m_rightX = 127.0f * other->rx;
	self->m_rightY = 127.0f * other->ry;
	self->m_rightZ = 127.0f * other->rz;
	self->m_upX = 127.0f * other->fx;
	self->m_upY = 127.0f * other->fy;
	self->m_upZ = 127.0f * other->fz;
	self->m_vecPos.x = other->px;
	self->m_vecPos.y = other->py;
	self->m_vecPos.z = other->pz;
}

void
CompressedMatrix_DecompressIntoFullMatrix(const CCompressedMatrixData *self, CMatrix *other)
{
	VectorMath3 right, forward, up;
	other->rx = self->m_rightX / 127.0f;
	other->ry = self->m_rightY / 127.0f;
	other->rz = self->m_rightZ / 127.0f;
	other->fx = self->m_upX / 127.0f;
	other->fy = self->m_upY / 127.0f;
	other->fz = self->m_upZ / 127.0f;

	// The up row is the cross product of the two others
	right.x = other->rx; right.y = other->ry; right.z = other->rz;
	forward.x = other->fx; forward.y = other->fy; forward.z = other->fz;
	up = VectorMath_Cross(right, forward);
	other->ux = up.x; other->uy = up.y; other->uz = up.z;

	other->px = self->m_vecPos.x;
	other->py = self->m_vecPos.y;
	other->pz = self->m_vecPos.z;
	MatrixMath_Reorthogonalise(other->f);
}
//- rouz edit (Claude)
