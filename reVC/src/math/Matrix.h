//+ rouz edit (Claude)
#pragma once
#include "MatrixData.h"
#include "MatrixMath.h"
#include "VectorMath.h"

//+ rouz edit (Claude)
// The RenderWare attachment and compressed matrices, in Matrix.c
#ifdef __cplusplus
extern "C" {
class CMatrix;
#else
typedef struct CMatrix CMatrix;
#endif
void Matrix_Attach(CMatrix *matrix, void *rwMatrix, bool owner);
void Matrix_AttachRW(CMatrix *matrix, void *rwMatrix, bool owner);
void Matrix_Detach(CMatrix *matrix);
void Matrix_Update(CMatrix *matrix);
void Matrix_UpdateRW(CMatrix *matrix);
void Matrix_Destruct(CMatrix *matrix);
void Matrix_Assign(CMatrix *matrix, const CMatrix *rhs);
void Matrix_CopyToRwMatrix(const CMatrix *matrix, void *rwMatrix);

// A matrix with its two first rows packed into bytes
typedef struct CCompressedMatrixData {
	CVector m_vecPos;
	int8 m_rightX;
	int8 m_rightY;
	int8 m_rightZ;
	int8 m_upX;
	int8 m_upY;
	int8 m_upZ;
} CCompressedMatrixData;
//+ rouz edit (Claude)
// The compressed matrix as savegames store it, with the 4 padding bytes of CCompressedMatrix
typedef struct CCompressedMatrixSaved {
	CCompressedMatrixData m;
	int32 _alignment;
} CCompressedMatrixSaved;
//- rouz edit (Claude)
void CompressedMatrix_CompressFromFullMatrix(CCompressedMatrixData *self, const CMatrix *other);
void CompressedMatrix_DecompressIntoFullMatrix(const CCompressedMatrixData *self, CMatrix *other);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

// C++ sees the CMatrix class, C sees its plain data, which is the same memory
#ifdef __cplusplus
class CMatrix : public CMatrixData
{
public:
	//+ rouz edit (Claude)
	CMatrix(void) {
		m_attachment = nil;
		m_hasRwMatrix = false;
	}
	CMatrix(CMatrix const &m) {
		m_attachment = nil;
		m_hasRwMatrix = false;
		Matrix_Assign(this, &m);
	}
	CMatrix(RwMatrix *matrix, bool owner = false) {
		m_attachment = nil;
		Matrix_Attach(this, matrix, owner);
	}
	//- rouz edit (Claude)
	CMatrix(float scale){
		m_attachment = nil;
		m_hasRwMatrix = false;
		SetScale(scale);
	}
	//+ rouz edit (Claude)
	~CMatrix(void) { Matrix_Destruct(this); }
	void Attach(RwMatrix *matrix, bool owner = false) { Matrix_Attach(this, matrix, owner); }
	void AttachRW(RwMatrix *matrix, bool owner = false) { Matrix_AttachRW(this, matrix, owner); }
	void Detach(void) { Matrix_Detach(this); }
	void Update(void) { Matrix_Update(this); }
	void UpdateRW(void) { Matrix_UpdateRW(this); }
	void operator=(CMatrix const &rhs) { Matrix_Assign(this, &rhs); }
	CMatrix &operator+=(CMatrix const &rhs) {
		GetRight() += rhs.GetRight();
		GetForward() += rhs.GetForward();
		GetUp() += rhs.GetUp();
		GetPosition() += rhs.GetPosition();
		return *this;
	}
	inline CMatrix &operator*=(CMatrix const &rhs);
	//- rouz edit (Claude)

	CVector &GetPosition(void) { return *(CVector*)&px; }
	CVector &GetRight(void) { return *(CVector*)&rx; }
	CVector &GetForward(void) { return *(CVector*)&fx; }
	CVector &GetUp(void) { return *(CVector*)&ux; }

	const CVector &GetPosition(void) const { return *(CVector*)&px; }
	const CVector &GetRight(void) const { return *(CVector*)&rx; }
	const CVector &GetForward(void) const { return *(CVector*)&fx; }
	const CVector &GetUp(void) const { return *(CVector*)&ux; }


	void SetTranslate(float x, float y, float z) { MatrixMath_SetTranslate(f, x, y, z); } // rouz edit (Claude)
	void SetTranslate(const CVector &trans){ SetTranslate(trans.x, trans.y, trans.z); }
	void Translate(float x, float y, float z){
		px += x;
		py += y;
		pz += z;
	}
	void Translate(const CVector &trans){ Translate(trans.x, trans.y, trans.z); }

	void SetScale(float s) { MatrixMath_SetScale(f, s); } // rouz edit (Claude)
	void Scale(float scale)
	{
		for (int i = 0; i < 3; i++)
			for (int j = 0; j < 3; j++)
				f[i][j] *= scale;
	}
	void Scale(float sx, float sy, float sz)
	{
		for (int i = 0; i < 3; i++){
			f[i][0] *= sx;
			f[i][1] *= sy;
			f[i][2] *= sz;
		}
	}


	//+ rouz edit (Claude)
	void SetRotateXOnly(float angle) { MatrixMath_SetRotateXOnly(f, angle); }
	void SetRotateYOnly(float angle) { MatrixMath_SetRotateYOnly(f, angle); }
	void SetRotateZOnly(float angle) { MatrixMath_SetRotateZOnly(f, angle); }
	void SetRotateX(float angle) {
		SetRotateXOnly(angle);
		px = 0.0f;
		py = 0.0f;
		pz = 0.0f;
	}
	void SetRotateY(float angle) {
		SetRotateYOnly(angle);
		px = 0.0f;
		py = 0.0f;
		pz = 0.0f;
	}
	void SetRotateZ(float angle) {
		SetRotateZOnly(angle);
		px = 0.0f;
		py = 0.0f;
		pz = 0.0f;
	}
	void SetRotate(float xAngle, float yAngle, float zAngle) { MatrixMath_SetRotate(f, xAngle, yAngle, zAngle); }
	void Rotate(float x, float y, float z) { MatrixMath_Rotate(f, x, y, z); }
	void RotateX(float x) { MatrixMath_RotateX(f, x); }
	void RotateY(float y) { MatrixMath_RotateY(f, y); }
	void RotateZ(float z) { MatrixMath_RotateZ(f, z); }

	void Reorthogonalise(void) { MatrixMath_Reorthogonalise(f); }
	void CopyOnlyMatrix(const CMatrix &other) { memcpy(this, &other, sizeof(f)); }
	void SetUnity(void) { MatrixMath_SetUnity(f); }
	void ResetOrientation(void) { MatrixMath_ResetOrientation(f); }

	void CopyToRwMatrix(RwMatrix* matrix) { Matrix_CopyToRwMatrix(this, matrix); }
	//- rouz edit (Claude)
	
	void SetTranslateOnly(float x, float y, float z) {
		px = x;
		py = y;
		pz = z;
	}
	void SetTranslateOnly(const CVector& pos) {
		SetTranslateOnly(pos.x, pos.y, pos.z);
	}
	void CheckIntegrity(){}
};


//+ rouz edit (Claude)
inline CMatrix &
Invert(const CMatrix &src, CMatrix &dst)
{
	// TODO: VU0 code
	MatrixMath_Invert(dst.f, src.f);
	return dst;
}

inline CMatrix
Invert(const CMatrix &matrix)
{
	CMatrix inv;
	return Invert(matrix, inv);
}

inline CMatrix
operator*(const CMatrix &m1, const CMatrix &m2)
{
	// TODO: VU0 code
	CMatrix out;
	MatrixMath_Multiply(out.f, m1.f, m2.f);
	return out;
}

inline CMatrix &
CMatrix::operator*=(CMatrix const &rhs)
{
	// TODO: VU0 code
	*this = *this * rhs;
	return *this;
}

// The CVector helpers that need CMatrix, declared in Vector.h
inline void
CVector::Normalise(void)
{
	VectorMath3 v = {x, y, z};
	VectorMath_Normalise(&v);
	x = v.x; y = v.y; z = v.z;
}

inline CVector
CrossProduct(const CVector &v1, const CVector &v2)
{
	VectorMath3 a = {v1.x, v1.y, v1.z}, b = {v2.x, v2.y, v2.z};
	VectorMath3 r = VectorMath_Cross(a, b);
	return CVector(r.x, r.y, r.z);
}

inline CVector
Multiply3x3(const CMatrix &mat, const CVector &vec)
{
	// TODO: VU0 code
	VectorMath3 v = {vec.x, vec.y, vec.z};
	VectorMath3 r = VectorMath_MatrixTimesVector3x3(mat.f, v);
	return CVector(r.x, r.y, r.z);
}

inline CVector
Multiply3x3(const CVector &vec, const CMatrix &mat)
{
	VectorMath3 v = {vec.x, vec.y, vec.z};
	VectorMath3 r = VectorMath_VectorTimesMatrix3x3(v, mat.f);
	return CVector(r.x, r.y, r.z);
}

inline CVector
operator*(const CMatrix &mat, const CVector &vec)
{
	// TODO: VU0 code
	VectorMath3 v = {vec.x, vec.y, vec.z};
	VectorMath3 r = VectorMath_MatrixTimesVector(mat.f, v);
	return CVector(r.x, r.y, r.z);
}

// The CVuVector transforms declared in VuVector.h
#include "VuVector.h"
inline void
TransformPoint(CVuVector &out, const CMatrix &mat, const CVuVector &in)
{
	VectorMath_TransformPoints(&out.x, 1, mat.f, &in, sizeof(in));
}

inline void
TransformPoint(CVuVector &out, const CMatrix &mat, const RwV3d &in)
{
	VectorMath_TransformPoints(&out.x, 1, mat.f, &in, sizeof(in));
}

inline void
TransformPoints(CVuVector *out, int n, const CMatrix &mat, const RwV3d *in, int stride)
{
	VectorMath_TransformPoints(&out->x, n, mat.f, in, stride);
}

inline void
TransformPoints(CVuVector *out, int n, const CMatrix &mat, const CVuVector *in)
{
	VectorMath_TransformPoints(&out->x, n, mat.f, in, sizeof(CVuVector));
}
//- rouz edit (Claude)
inline CVector MultiplyInverse(const CMatrix &mat, const CVector &vec)
{
	CVector v(vec.x - mat.px, vec.y - mat.py, vec.z - mat.pz);
	return CVector(
		mat.rx * v.x + mat.ry * v.y + mat.rz * v.z,
		mat.fx * v.x + mat.fy * v.y + mat.fz * v.z,
		mat.ux * v.x + mat.uy * v.y + mat.uz * v.z);
}



//+ rouz edit (Claude)
class CCompressedMatrixNotAligned : public CCompressedMatrixData
{
public:
	void CompressFromFullMatrix(CMatrix &other) { CompressedMatrix_CompressFromFullMatrix(this, &other); }
	void DecompressIntoFullMatrix(CMatrix &other) { CompressedMatrix_DecompressIntoFullMatrix(this, &other); }
};
//- rouz edit (Claude)

class CCompressedMatrix : public CCompressedMatrixNotAligned
{
	int _alignment; // no clue what would this align to
};

static_assert(sizeof(CCompressedMatrixNotAligned) == 20 && sizeof(CCompressedMatrix) == 24, "compressed matrix sizes, saved by Pools.cpp"); // rouz edit (Claude)
static_assert(sizeof(CCompressedMatrixSaved) == sizeof(CCompressedMatrix), "the C save layout of a compressed matrix must match CCompressedMatrix"); // rouz edit (Claude)
static_assert(sizeof(CMatrix) == sizeof(CMatrixData), "CMatrix must hold no data beyond CMatrixData so C sees the same layout");
#else
// The C view of CMatrix has the same fields as CMatrixData under the struct tag CMatrix, which older C headers already declare
typedef struct CMatrix {
	CMATRIXDATA_FIELDS
} CMatrix;
#endif
//- rouz edit (Claude)
