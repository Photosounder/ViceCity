//+ rouz edit (Claude)
// The plain vector and matrix math of the fake RenderWare API, moved from fake.cpp
#include "common.h"
#include <math.h>
#include <string.h>
#include "rtquat.h"

void *RwCalloc(size_t numObj, size_t sizeObj) {
	void *mem = RwMalloc(numObj*sizeObj);
	if(mem)
		memset(mem, 0, numObj*sizeObj);
	return mem;
}

RwReal RwV3dLength(const RwV3d * in) { return sqrtf(in->x*in->x + in->y*in->y + in->z*in->z); }
//+ rouz edit (ChatGPT)
RwReal RwV3dNormalize(RwV3d *out, const RwV3d *in)
{
	// Normalize into a temporary so the input and output vectors may alias
	if(!out || !in)
		return 0.0f;
	const RwV3d source = *in;
	const float lengthSquared = source.x*source.x + source.y*source.y + source.z*source.z;
	if(!isfinite(lengthSquared) || lengthSquared <= 0.0f){
		*out = (RwV3d){ 0.0f, 0.0f, 0.0f };
		return 0.0f;
	}
	// Return the original magnitude after writing the unit vector
	const float magnitude = sqrtf(lengthSquared);
	const float inverseMagnitude = 1.0f/magnitude;
	*out = (RwV3d){ source.x*inverseMagnitude, source.y*inverseMagnitude, source.z*inverseMagnitude };
	return magnitude;
}
//- rouz edit (ChatGPT)
// Each result is built in a temporary first, like librw's add, sub, scale and neg, so the output may alias an input
void RwV3dAdd(RwV3d * out, const RwV3d * ina, const RwV3d * inb) { *out = (RwV3d){ ina->x+inb->x, ina->y+inb->y, ina->z+inb->z }; }
void RwV3dSub(RwV3d * out, const RwV3d * ina, const RwV3d * inb) { *out = (RwV3d){ ina->x-inb->x, ina->y-inb->y, ina->z-inb->z }; }
void RwV3dScale(RwV3d * out, const RwV3d * in, RwReal scalar) { *out = (RwV3d){ in->x*scalar, in->y*scalar, in->z*scalar }; }
void RwV3dIncrementScaled(RwV3d * out,  const RwV3d * in, RwReal scalar) { *out = (RwV3d){ out->x + in->x*scalar, out->y + in->y*scalar, out->z + in->z*scalar }; }
void RwV3dNegate(RwV3d * out, const RwV3d * in) { *out = (RwV3d){ -in->x, -in->y, -in->z }; }
RwReal RwV3dDotProduct(const RwV3d * ina, const RwV3d * inb) { return ina->x*inb->x + ina->y*inb->y + ina->z*inb->z; }
//+ rouz edit (ChatGPT)
void RwV3dCrossProduct(RwV3d *out, const RwV3d *a, const RwV3d *b)
{
	// Snapshot both inputs so the output may alias either operand
	if(!out || !a || !b)
		return;
	const RwV3d left = *a;
	const RwV3d right = *b;
	*out = (RwV3d){ left.y*right.z-left.z*right.y,
		left.z*right.x-left.x*right.z,
		left.x*right.y-left.y*right.x };
}
//- rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
RwV3d *RwV3dTransformVectors(RwV3d *vectorsOut, const RwV3d *vectorsIn,
	RwInt32 numVectors, const RwMatrix *matrix)
{
	// Transform each direction with the matrix basis while excluding translation
	if(!vectorsOut || !vectorsIn || !matrix || numVectors <= 0)
		return vectorsOut;
	for(RwInt32 i = 0; i < numVectors; i++){
		const RwV3d source = vectorsIn[i];
		vectorsOut[i].x = matrix->right.x*source.x + matrix->up.x*source.y + matrix->at.x*source.z;
		vectorsOut[i].y = matrix->right.y*source.x + matrix->up.y*source.y + matrix->at.y*source.z;
		vectorsOut[i].z = matrix->right.z*source.x + matrix->up.z*source.y + matrix->at.z*source.z;
	}
	return vectorsOut;
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
static bool normalizeRwVector(RwV3d *vector)
{
	// Reject zero or non-finite axes before normalizing them
	const float lengthSquared = vector->x*vector->x + vector->y*vector->y + vector->z*vector->z;
	if(!isfinite(lengthSquared) || lengthSquared <= 1.0e-12f)
		return false;
	// Scale a valid axis to unit length
	const float inverseLength = 1.0f/sqrtf(lengthSquared);
	vector->x *= inverseLength;
	vector->y *= inverseLength;
	vector->z *= inverseLength;
	return isfinite(vector->x) && isfinite(vector->y) && isfinite(vector->z);
}

static void orthonormalizeRwMatrix(RwMatrix *matrix)
{
	// Select the basis orientation used by the active renderer
#ifdef REVC_SOFTWARE_POLYGONS
	const float orientation = -1.0f;
#else
	const float orientation = 1.0f;
#endif
	// Start from the matrix right and forward axes while retaining its translation
	if(!matrix)
		return;
	RwV3d right = matrix->right;
	RwV3d forward = matrix->at;
	const RwV3d originalUp = matrix->up;
	RwV3d up;
	if(!normalizeRwVector(&right)){
		right.x = orientation*(originalUp.y*forward.z-originalUp.z*forward.y);
		right.y = orientation*(originalUp.z*forward.x-originalUp.x*forward.z);
		right.z = orientation*(originalUp.x*forward.y-originalUp.y*forward.x);
		if(!normalizeRwVector(&right))
			return;
	}
	// Remove scale and skew from forward, recovering it from up if needed
	const float projection = forward.x*right.x + forward.y*right.y + forward.z*right.z;
	forward.x -= right.x*projection;
	forward.y -= right.y*projection;
	forward.z -= right.z*projection;
	if(!normalizeRwVector(&forward)){
		forward.x = orientation*(right.y*originalUp.z-right.z*originalUp.y);
		forward.y = orientation*(right.z*originalUp.x-right.x*originalUp.z);
		forward.z = orientation*(right.x*originalUp.y-right.y*originalUp.x);
		if(!normalizeRwVector(&forward))
			return;
	}
	// Rebuild up in native right-up-forward order or the software renderer convention
	up.x = orientation*(forward.y*right.z-forward.z*right.y);
	up.y = orientation*(forward.z*right.x-forward.x*right.z);
	up.z = orientation*(forward.x*right.y-forward.y*right.x);
	if(!normalizeRwVector(&up))
		return;
	// Store the normalized basis and refresh librw's matrix flags
	matrix->right = right;
	matrix->up = up;
	matrix->at = forward;
	RwMatrixUpdate(matrix);
}
//- rouz edit (ChatGPT)

void RwMatrixCopy(RwMatrix * dstMatrix, const RwMatrix * srcMatrix) { *dstMatrix = *srcMatrix; }

// librw's V3d::transformPoints, the points can be transformed in place
RwV3d *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints, const RwMatrix *m)
{
	RwInt32 i;
	RwV3d tmp;
	for(i = 0; i < numPoints; i++){
		tmp.x = pointsIn[i].x*m->right.x + pointsIn[i].y*m->up.x + pointsIn[i].z*m->at.x + m->pos.x;
		tmp.y = pointsIn[i].x*m->right.y + pointsIn[i].y*m->up.y + pointsIn[i].z*m->at.y + m->pos.y;
		tmp.z = pointsIn[i].x*m->right.z + pointsIn[i].y*m->up.z + pointsIn[i].z*m->at.z + m->pos.z;
		pointsOut[i] = tmp;
	}
	return pointsOut;
}

// librw's identity matrix, flagged IDENTITY (0x20000) and TYPEORTHONORMAL (3), checked in RwHelper_native.cpp
void RwMatrixSetIdentity(RwMatrix *matrix)
{
	static const RwMatrix identMat = {
		{ 1.0f, 0.0f, 0.0f }, 0x20000|3,
		{ 0.0f, 1.0f, 0.0f }, 0,
		{ 0.0f, 0.0f, 1.0f }, 0,
		{ 0.0f, 0.0f, 0.0f }, 0
	};
	*matrix = identMat;
}

// librw's Matrix::mult, skipping the product when either matrix is flagged IDENTITY (0x20000)
RwMatrix *RwMatrixMultiply(RwMatrix *dst, const RwMatrix *src1, const RwMatrix *src2)
{
	if(src1->flags & 0x20000)
		*dst = *src2;
	else if(src2->flags & 0x20000)
		*dst = *src1;
	else{
		// librw's Matrix::mult_, written field by field in the same order so aliasing behaves the same
		dst->right.x = src1->right.x*src2->right.x + src1->right.y*src2->up.x + src1->right.z*src2->at.x;
		dst->right.y = src1->right.x*src2->right.y + src1->right.y*src2->up.y + src1->right.z*src2->at.y;
		dst->right.z = src1->right.x*src2->right.z + src1->right.y*src2->up.z + src1->right.z*src2->at.z;
		dst->up.x    = src1->up.x*src2->right.x    + src1->up.y*src2->up.x    + src1->up.z*src2->at.x;
		dst->up.y    = src1->up.x*src2->right.y    + src1->up.y*src2->up.y    + src1->up.z*src2->at.y;
		dst->up.z    = src1->up.x*src2->right.z    + src1->up.y*src2->up.z    + src1->up.z*src2->at.z;
		dst->at.x    = src1->at.x*src2->right.x    + src1->at.y*src2->up.x    + src1->at.z*src2->at.x;
		dst->at.y    = src1->at.x*src2->right.y    + src1->at.y*src2->up.y    + src1->at.z*src2->at.y;
		dst->at.z    = src1->at.x*src2->right.z    + src1->at.y*src2->up.z    + src1->at.z*src2->at.z;
		dst->pos.x   = src1->pos.x*src2->right.x   + src1->pos.y*src2->up.x   + src1->pos.z*src2->at.x + src2->pos.x;
		dst->pos.y   = src1->pos.x*src2->right.y   + src1->pos.y*src2->up.y   + src1->pos.z*src2->at.y + src2->pos.y;
		dst->pos.z   = src1->pos.x*src2->right.z   + src1->pos.y*src2->up.z   + src1->pos.z*src2->at.z + src2->pos.z;
		dst->flags = src1->flags & src2->flags;
	}
	return dst;
}

// librw's Matrix::transform, combining op with matrix as replacement, before it or after it
RwMatrix *RwMatrixTransform(RwMatrix *matrix, const RwMatrix *op, RwOpCombineType combineOp)
{
	RwMatrix tmp;
	switch(combineOp){
	case rwCOMBINEREPLACE:
		*matrix = *op;
		break;
	case rwCOMBINEPRECONCAT:
		RwMatrixMultiply(&tmp, op, matrix);
		*matrix = tmp;
		break;
	case rwCOMBINEPOSTCONCAT:
		RwMatrixMultiply(&tmp, matrix, op);
		*matrix = tmp;
		break;
	}
	return matrix;
}

// librw's Matrix::invert, with invertOrthonormal and invertGeneral written in the same order so aliasing behaves the same
RwMatrix *RwMatrixInvert(RwMatrix *dst, const RwMatrix *src)
{
	float det, invdet;
	if(src->flags & 0x20000)
		*dst = *src;
	else if((src->flags & 3) == 3){
		// Orthonormal, transpose the rotation and rotate the negated position
		dst->right.x = src->right.x;
		dst->right.y = src->up.x;
		dst->right.z = src->at.x;
		dst->up.x = src->right.y;
		dst->up.y = src->up.y;
		dst->up.z = src->at.y;
		dst->at.x = src->right.z;
		dst->at.y = src->up.z;
		dst->at.z = src->at.z;
		dst->pos.x = -(src->pos.x*src->right.x +
		               src->pos.y*src->right.y +
		               src->pos.z*src->right.z);
		dst->pos.y = -(src->pos.x*src->up.x +
		               src->pos.y*src->up.y +
		               src->pos.z*src->up.z);
		dst->pos.z = -(src->pos.x*src->at.x +
		               src->pos.y*src->at.y +
		               src->pos.z*src->at.z);
		dst->flags = 3;
	}else{
		// General, the cofactors over the determinant
		dst->right.x = src->up.y*src->at.z - src->up.z*src->at.y;
		dst->right.y = src->at.y*src->right.z - src->at.z*src->right.y;
		dst->right.z = src->right.y*src->up.z - src->right.z*src->up.y;
		det = src->up.x * dst->right.y + src->at.x * dst->right.z + dst->right.x * src->right.x;
		invdet = 1.0;
		if(det != 0.0f)
			invdet = 1.0f/det;
		dst->right.x *= invdet;
		dst->right.y *= invdet;
		dst->right.z *= invdet;
		dst->up.x = invdet * (src->up.z*src->at.x - src->up.x*src->at.z);
		dst->up.y = invdet * (src->at.z*src->right.x - src->at.x*src->right.z);
		dst->up.z = invdet * (src->right.z*src->up.x - src->right.x*src->up.z);
		dst->at.x = invdet * (src->up.x*src->at.y - src->up.y*src->at.x);
		dst->at.y = invdet * (src->at.x*src->right.y - src->at.y*src->right.x);
		dst->at.z = invdet * (src->right.x*src->up.y - src->right.y*src->up.x);
		dst->pos.x = -(src->pos.x*dst->right.x + src->pos.y*dst->up.x + src->pos.z*dst->at.x);
		dst->pos.y = -(src->pos.x*dst->right.y + src->pos.y*dst->up.y + src->pos.z*dst->at.y);
		dst->pos.z = -(src->pos.x*dst->right.z + src->pos.y*dst->up.z + src->pos.z*dst->at.z);
		dst->flags &= ~0x20000;
	}
	return dst;
}

// librw's Matrix::scale, an identity with the scale on the diagonal and the IDENTITY flag cleared
RwMatrix *RwMatrixScale(RwMatrix *matrix, const RwV3d *scale, RwOpCombineType combineOp)
{
	RwMatrix scl;
	RwMatrixSetIdentity(&scl);
	scl.right.x = scale->x;
	scl.up.y = scale->y;
	scl.at.z = scale->z;
	scl.flags &= ~0x20000;
	return RwMatrixTransform(matrix, &scl, combineOp);
}

// librw's Matrix::translate, an identity with the translation and the IDENTITY flag cleared
RwMatrix *RwMatrixTranslate(RwMatrix *matrix, const RwV3d *translation, RwOpCombineType combineOp)
{
	RwMatrix trans;
	RwMatrixSetIdentity(&trans);
	trans.pos = *translation;
	trans.flags &= ~0x20000;
	return RwMatrixTransform(matrix, &trans, combineOp);
}

// librw's Matrix::rotate with makeRotation, the angle is in degrees
// librw's mult of two rw::Quat
static RtQuat QuatMult(const RtQuat *q, const RtQuat *p)
{
	RtQuat r;
	r.real   = q->real*p->real   - q->imag.x*p->imag.x - q->imag.y*p->imag.y - q->imag.z*p->imag.z;
	r.imag.x = q->real*p->imag.x + q->imag.x*p->real   + q->imag.y*p->imag.z - q->imag.z*p->imag.y;
	r.imag.y = q->real*p->imag.y + q->imag.y*p->real   + q->imag.z*p->imag.x - q->imag.x*p->imag.z;
	r.imag.z = q->real*p->imag.z + q->imag.z*p->real   + q->imag.x*p->imag.y - q->imag.y*p->imag.x;
	return r;
}

RtQuat *RtQuatRotate(RtQuat *quat, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp)
{
	RtQuat rot;
	float inv, s;

	// Build the rotation from degrees, as rw::Quat::rotation does from the radians fake.cpp gave it
	angle = angle/180.0f*3.14159f;
	inv = 1.0f/sqrtf(axis->x*axis->x + axis->y*axis->y + axis->z*axis->z);
	s = sinf(angle/2.0f);
	rot.real = cosf(angle/2.0f);
	rot.imag.x = axis->x*inv*s;
	rot.imag.y = axis->y*inv*s;
	rot.imag.z = axis->z*inv*s;

	// Combine it with the quaternion, as rw::Quat::rotate does
	switch(combineOp){
	case rwCOMBINEREPLACE: *quat = rot; break;
	case rwCOMBINEPRECONCAT: *quat = QuatMult(quat, &rot); break;
	case rwCOMBINEPOSTCONCAT: *quat = QuatMult(&rot, quat); break;
	}
	return quat;
}

void RtQuatConvertToMatrix(const RtQuat *const qpQuat, RwMatrix *const mpMatrix)
{
	const RtQuat *q = qpQuat;
	float xx = q->imag.x*q->imag.x, yy = q->imag.y*q->imag.y, zz = q->imag.z*q->imag.z;
	float yz = q->imag.y*q->imag.z, zx = q->imag.z*q->imag.x, xy = q->imag.x*q->imag.y;
	float wx = q->real*q->imag.x, wy = q->real*q->imag.y, wz = q->real*q->imag.z;

	// Replace the matrix with the quaternion's rotation, as rw::Matrix::makeRotation does
	mpMatrix->right.x = 1.0f - 2.0f*(yy + zz);
	mpMatrix->right.y =        2.0f*(xy + wz);
	mpMatrix->right.z =        2.0f*(zx - wy);
	mpMatrix->up.x =        2.0f*(xy - wz);
	mpMatrix->up.y = 1.0f - 2.0f*(xx + zz);
	mpMatrix->up.z =        2.0f*(yz + wx);
	mpMatrix->at.x =        2.0f*(zx + wy);
	mpMatrix->at.y =        2.0f*(yz - wx);
	mpMatrix->at.z = 1.0f - 2.0f*(xx + yy);
	mpMatrix->pos.x = 0.0f;
	mpMatrix->pos.y = 0.0f;
	mpMatrix->pos.z = 0.0f;
	mpMatrix->flags = 3;	// rw::Matrix::TYPEORTHONORMAL
}

RwMatrix *RwMatrixRotate(RwMatrix *matrix, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp)
{
	RwMatrix rot = { 0 };
	RwV3d v;
	float len, s, c, t;
	// Normalize the axis, leaving a zero axis as it is
	len = axis->x*axis->x + axis->y*axis->y + axis->z*axis->z;
	if(len != 0.0f) len = 1.0f/sqrtf(len);
	v.x = axis->x*len;
	v.y = axis->y*len;
	v.z = axis->z*len;
	angle = angle*(float)M_PI/180.0f;
	s = sinf(angle);
	c = cosf(angle);
	t = 1.0f - c;
	// Build the axis-angle rotation, flagged TYPEORTHONORMAL
	rot.right.x = c + v.x*v.x*t;
	rot.right.y = v.x*v.y*t + v.z*s;
	rot.right.z = v.z*v.x*t - v.y*s;
	rot.up.x = v.x*v.y*t - v.z*s;
	rot.up.y = c + v.y*v.y*t;
	rot.up.z = v.y*v.z*t + v.x*s;
	rot.at.x = v.z*v.x*t + v.y*s;
	rot.at.y = v.y*v.z*t - v.x*s;
	rot.at.z = c + v.z*v.z*t;
	rot.pos.x = 0.0;
	rot.pos.y = 0.0;
	rot.pos.z = 0.0;
	rot.flags = 3;
	return RwMatrixTransform(matrix, &rot, combineOp);
}

// librw's Matrix::update, clearing the IDENTITY and type flags after the matrix was changed
RwMatrix *RwMatrixUpdate(RwMatrix *matrix)
{
	matrix->flags &= ~(0x20000|3);
	return matrix;
}
//+ rouz edit (ChatGPT)
RwMatrix *RwMatrixOrthoNormalize(RwMatrix *matrixOut, const RwMatrix *matrixIn)
{
	// Copy first so callers may normalize a matrix in place
	if(!matrixOut || !matrixIn)
		return nil;
	*matrixOut = *matrixIn;
	orthonormalizeRwMatrix(matrixOut);
	return matrixOut;
}
//- rouz edit (ChatGPT)
//- rouz edit (Claude)
