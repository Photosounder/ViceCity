//+ rouz edit (Claude)
#pragma once
#include <stdint.h>

// Colour with red, green, blue and alpha bytes, shared with C: C sees the plain data, C++ also gets the constructors and comparisons
typedef struct CRGBA CRGBA;
struct CRGBA
{
	union
	{
		uint32_t color32;
		struct { uint8_t r, g, b, a; };
		struct { uint8_t red, green, blue, alpha; };
	};
#ifdef __cplusplus

	CRGBA(void) { }
	CRGBA(uint8_t r, uint8_t g, uint8_t b, uint8_t a) : r(r), g(g), b(b), a(a) { }

	bool operator ==(const CRGBA &right)
	{
		return this->r == right.r && this->g == right.g && this->b == right.b && this->a == right.a;
	}

	bool operator !=(const CRGBA &right)
	{
		return !(*this == right);
	}

	CRGBA &operator =(const CRGBA &right)
	{
		this->r = right.r;
		this->g = right.g;
		this->b = right.b;
		this->a = right.a;
		return *this;
	}
#endif
};

// Colour value from its four bytes, for C (C++ code can use the constructor)
static inline CRGBA RGBA_Make(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
	CRGBA c;

	c.r = r;
	c.g = g;
	c.b = b;
	c.a = a;
	return c;
}

//- rouz edit (Claude)
