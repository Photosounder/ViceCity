//+ rouz edit (Claude)
// Time-of-day and weather interpolated tweak values of the Neo pipelines, moved out of custompipes.cpp
#include "common.h"

#if defined(LIBRW) && defined(EXTENDED_PIPELINES)

#include <stdio.h>
#include "Clock.h"
#include "Weather.h"
#include "custompipes.h"

#define INTERP_SETUP \
		int h1 = Clock_GetHours();								  \
		int h2 = (h1+1)%24;										  \
		int w1 = Weather_OldWeatherType;								  \
		int w2 = Weather_NewWeatherType;								  \
		float timeInterp = (Clock_GetSeconds()/60.0f + Clock_GetMinutes())/60.0f;	  \
		float c0 = (1.0f-timeInterp)*(1.0f-Weather_InterpolationValue);				  \
		float c1 = timeInterp*(1.0f-Weather_InterpolationValue);					  \
		float c2 = (1.0f-timeInterp)*Weather_InterpolationValue;					  \
		float c3 = timeInterp*Weather_InterpolationValue;
#define INTERP(v) v[h1][w1]*c0 + v[h2][w1]*c1 + v[h1][w2]*c2 + v[h2][w2]*c3;
#define INTERPF(v,f) v[h1][w1].f*c0 + v[h2][w1].f*c1 + v[h1][w2].f*c2 + v[h2][w2].f*c3;

void
CustomPipes_InitInterpolatedFloat(CustomPipesInterpolatedFloat *v, float init)
{
	int h, w;

	v->curInterpolator = 61;	// compared against second
	for(h = 0; h < 24; h++)
		for(w = 0; w < NUMWEATHERS; w++)
			v->data[h][w] = init;
}

float
CustomPipes_GetInterpolatedFloat(CustomPipesInterpolatedFloat *v)
{
	if(v->curInterpolator != Clock_GetSeconds()){
		INTERP_SETUP
		v->curVal = INTERP(v->data);
		v->curInterpolator = Clock_GetSeconds();
	}
	return v->curVal;
}

void
CustomPipes_InitInterpolatedColor(CustomPipesInterpolatedColor *v, const CustomPipesColor *init)
{
	int h, w;

	v->curInterpolator = 61;	// compared against second
	for(h = 0; h < 24; h++)
		for(w = 0; w < NUMWEATHERS; w++)
			v->data[h][w] = *init;
}

CustomPipesColor
CustomPipes_GetInterpolatedColor(CustomPipesInterpolatedColor *v)
{
	if(v->curInterpolator != Clock_GetSeconds()){
		INTERP_SETUP
		v->curVal.r = INTERPF(v->data, r);
		v->curVal.g = INTERPF(v->data, g);
		v->curVal.b = INTERPF(v->data, b);
		v->curVal.a = INTERPF(v->data, a);
		v->curInterpolator = Clock_GetSeconds();
	}
	return v->curVal;
}

static void
ReadTweakValue(void *interp, int kind, char *s, int line, int field)
{
	int r, g, b, a;
	CustomPipesColor *col;

	// Floats are read as is
	if(kind == CUSTOMPIPES_TWEAK_FLOAT){
		sscanf(s, "%f", &((CustomPipesInterpolatedFloat*)interp)->data[line][field]);
		return;
	}
	// Colours have 0-255 alpha, lights have 0-100 alpha
	sscanf(s, "%i, %i, %i, %i", &r, &g, &b, &a);
	col = &((CustomPipesInterpolatedColor*)interp)->data[line][field];
	col->r = r/255.0f;
	col->g = g/255.0f;
	col->b = b/255.0f;
	col->a = kind == CUSTOMPIPES_TWEAK_LIGHT ? a/100.0f : a/255.0f;
}

char*
CustomPipes_ReadTweakValueTable(char *fp, void *interp, int kind)
{
	char buf[24], *p;
	int c;
	int line, field;

	line = 0;
	c = *fp++;
	while(c != '\0' && line < 24){
		field = 0;
		if(c != '\0' && c != '#'){
			while(c != '\0' && c != '\n' && field < NUMWEATHERS){
				p = buf;
				while(c != '\0' && c == '\t')
					c = *fp++;
				*p++ = c;
				while(c = *fp++, c != '\0' && c != '\t' && c != '\n')
					*p++ = c;
				*p++ = '\0';
				ReadTweakValue(interp, kind, buf, line, field);
				field++;
			}
			line++;
		}
		while(c != '\0' && c != '\n')
			c = *fp++;
		c = *fp++;
	}
	return fp-1;
}

#endif
//- rouz edit (Claude)
