//+ rouz edit (ChatGPT)
#pragma once

#ifdef __cplusplus // rouz edit (Claude)
class TYPEALIGN(16) CVuVector : public CVector
{
public:
	float w;
	CVuVector(void) {}
	CVuVector(float x, float y, float z) : CVector(x, y, z) {}
	CVuVector(float x, float y, float z, float w) : CVector(x, y, z), w(w) {}
	CVuVector(const CVector &v) : CVector(v.x, v.y, v.z) {}
	CVuVector(const RwV3d &v) : CVector(v) {}
/*
	void Normalise(void) {
		float sq = MagnitudeSqr();
		// TODO: VU0 code
		if(sq > 0.0f){
			float invsqrt = RecipSqrt(sq);
			x *= invsqrt;
			y *= invsqrt;
			z *= invsqrt;
		}else
			x = 1.0f;
	}
*/

	// TODO: operator-
};

//+ rouz edit (Claude)
// Defined in Matrix.h, the unused TransformColLines and TransformColSpheres were removed with math.cpp
inline void TransformPoint(CVuVector &out, const CMatrix &mat, const CVuVector &in);
inline void TransformPoint(CVuVector &out, const CMatrix &mat, const RwV3d &in);
inline void TransformPoints(CVuVector *out, int n, const CMatrix &mat, const RwV3d *in, int stride);
inline void TransformPoints(CVuVector *out, int n, const CMatrix &mat, const CVuVector *in);
//- rouz edit (Claude)
#else // rouz edit (Claude)
//+ rouz edit (Claude)
// C layout of CVuVector, matching the C++ class (CVector plus w, 16-byte aligned)
typedef struct TYPEALIGN(16) CVuVector
{
	float x, y, z, w;
} CVuVector;
//- rouz edit (Claude)
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
