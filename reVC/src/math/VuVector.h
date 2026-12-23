//+ rouz edit (ChatGPT)
#pragma once

//+ rouz edit (Claude)
// C layout of CVuVector, matching the C++ class (CVector plus w, 16-byte aligned)
typedef struct TYPEALIGN(16) CVuVector
{
	float x, y, z, w;
} CVuVector;
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
