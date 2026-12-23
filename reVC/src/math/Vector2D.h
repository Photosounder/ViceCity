#pragma once

//+ rouz edit (Claude)
// Plain 2D vector shared with C: only the x and y fields are visible to C, the C++ members below are not part of the data
typedef struct CVector2D CVector2D;
struct CVector2D
{
	float x, y;
#ifdef __cplusplus
//- rouz edit (Claude)
	CVector2D(void) {}
	CVector2D(float x, float y) : x(x), y(y) {}
	CVector2D operator+(const CVector2D &rhs) const {
		return CVector2D(x+rhs.x, y+rhs.y);
	}
#endif // rouz edit (Claude)
};

//+ rouz edit (Claude)
