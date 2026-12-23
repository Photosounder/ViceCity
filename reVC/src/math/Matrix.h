//+ rouz edit (Claude)
#pragma once
#include "MatrixData.h"
#include "MatrixMath.h"
#include "VectorMath.h"

//+ rouz edit (Claude)
// The RenderWare attachment and compressed matrices, in Matrix.c
typedef struct CMatrix CMatrix;
#ifdef __cplusplus
extern "C" {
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
// The C view of CMatrix has the same fields as CMatrixData under the struct tag CMatrix, which older C headers already declare
typedef struct CMatrix {
	CMATRIXDATA_FIELDS
} CMatrix;
//- rouz edit (Claude)
