#include "common.h"
#ifdef VU_COLLISION
#include "VuVector.h"
#include "VuCollision.h"
#include "General.h"

//+ rouz edit (Claude)
// C helpers standing in for the CVuVector/CVector operators
static CVuVector Vu3(float x, float y, float z) { CVuVector r; r.x = x; r.y = y; r.z = z; r.w = 0.0f; return r; }
static CVuVector VuAdd(const CVuVector *a, const CVuVector *b) { return Vu3(a->x + b->x, a->y + b->y, a->z + b->z); }
static CVuVector VuSub(const CVuVector *a, const CVuVector *b) { return Vu3(a->x - b->x, a->y - b->y, a->z - b->z); }
static CVuVector VuScale(const CVuVector *a, float f) { return Vu3(a->x * f, a->y * f, a->z * f); }
static float VuDot(const CVuVector *a, const CVuVector *b) { return a->x * b->x + a->y * b->y + a->z * b->z; }
static float VuMagSqr(const CVuVector *a) { return VuDot(a, a); }
static CVuVector VuCross(CVuVector a, CVuVector b) { return Vu3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
//- rouz edit (Claude)

#ifndef GTA_PS2
int16 vi01;
CVuVector vf01;
CVuVector vf02;
CVuVector vf03;

CVuVector
DistanceBetweenSphereAndLine(const CVuVector *center, const CVuVector *p0, const CVuVector *line)
{
	// center  VF12
	// p0      VF14
	// line    VF15
	CVuVector ret;	// VF16
	CVuVector p1 = VuAdd(p0, line); // rouz edit (Claude)
	CVuVector dist0 = VuSub(center, p0);	// VF20 // rouz edit (Claude)
	CVuVector dist1 = VuSub(center, &p1);	// VF25 // rouz edit (Claude)
	float lenSq = VuMagSqr(line);	// VF21 // rouz edit (Claude)
	float distSq0 = VuMagSqr(&dist0);	// VF22 // rouz edit (Claude)
	float distSq1 = VuMagSqr(&dist1); // rouz edit (Claude)
	float dot = VuDot(&dist0, line);	// VF23 // rouz edit (Claude)
	if(dot < 0.0f){
		// not above line, closest to p0
		ret = *p0; // rouz edit (Claude)
		ret.w = distSq0;
		return ret;
	}
	float t = dot/lenSq;	// param of nearest point on infinite line
	if(t > 1.0f){
		// not above line, closest to p1
		ret = p1;
		ret.w = distSq1;
		return ret;
	}
	// closest to line
	//+ rouz edit (Claude)
	CVuVector lt = VuScale(line, t);
	ret = VuAdd(p0, &lt);
	CVuVector rc = VuSub(&ret, center);
	ret.w = VuMagSqr(&rc);
	//- rouz edit (Claude)
	return ret;
}
static int SignFlags(const CVuVector *v) // rouz edit (Claude)
{
	int f = 0;
	if(v->x < 0.0f) f |= 1;
	if(v->y < 0.0f) f |= 2;
	if(v->z < 0.0f) f |= 4;
	return f;
}
#endif

void
LineToTriangleCollision(const CVuVector *p0, const CVuVector *p1,
	const CVuVector *v0, const CVuVector *v1, const CVuVector *v2,
	const CVuVector *plane)
{
#ifdef GTA_PS2
	__asm__ volatile (
		".set noreorder\n"
		"lqc2	vf12, 0x0(%0)\n"
		"lqc2	vf13, 0x0(%1)\n"
		"lqc2	vf14, 0x0(%2)\n"
		"lqc2	vf15, 0x0(%3)\n"
		"lqc2	vf16, 0x0(%4)\n"
		"lqc2	vf17, 0x0(%5)\n"
		"vcallms	Vu0LineToTriangleCollisionStart\n"
		".set reorder\n"
		:
		: "r" (p0), "r" (p1), "r" (v0), "r" (v1), "r" (v2), "r" (plane)
	);
#else
	float dot0 = VuDot(plane, p0); // rouz edit (Claude)
	float dot1 = VuDot(plane, p1); // rouz edit (Claude)
	float dist0 = plane->w - dot0; // rouz edit (Claude)
	float dist1 = plane->w - dot1; // rouz edit (Claude)

	// if points are on the same side, no collision
	if(dist0 * dist1 > 0.0f){
		vi01 = 0;
		return;
	}

	CVuVector diff = VuSub(p1, p0); // rouz edit (Claude)
	float t = dist0/(dot1 - dot0);
	CVuVector difft = VuScale(&diff, t); // rouz edit (Claude)
	CVuVector p = VuAdd(p0, &difft); // rouz edit (Claude)
	p.w = 0.0f;
	vf01 = p;
	vf03.x = t;

	// Check if point is inside
	//+ rouz edit (Claude)
	CVuVector cross1 = VuCross(VuSub(&p, v0), VuSub(v1, v0));
	CVuVector cross2 = VuCross(VuSub(&p, v1), VuSub(v2, v1));
	CVuVector cross3 = VuCross(VuSub(&p, v2), VuSub(v0, v2));
	//- rouz edit (Claude)
	// Only check relevant directions
	// Delegate the mask of the relevant axes to the C implementation
	int flagmask = General_AxisFlagMask(plane->x, plane->y, plane->z, 0.5f); // rouz edit (Claude)
	int flags1 = SignFlags(&cross1) & flagmask; // rouz edit (Claude)
	int flags2 = SignFlags(&cross2) & flagmask; // rouz edit (Claude)
	int flags3 = SignFlags(&cross3) & flagmask; // rouz edit (Claude)
	// inside if on the same side of all edges
	if(flags1 != flags2 || flags1 != flags3){
		vi01 = 0;
		return;
	}
	vi01 = 1;
	vf02 = *plane; // rouz edit (Claude)
	return;
#endif
}

void
LineToTriangleCollisionCompressed(const CVuVector *p0, const CVuVector *p1, VuTriangle *tri)
{
#ifdef GTA_PS2
	__asm__ volatile (
		".set noreorder\n"
		"lqc2	vf12, 0x0(%0)\n"
		"lqc2	vf13, 0x0(%1)\n"
		"lqc2	vf14, 0x0(%2)\n"
		"lqc2	vf15, 0x10(%2)\n"
		"lqc2	vf16, 0x20(%2)\n"
		"lqc2	vf17, 0x30(%2)\n"
		"vcallms	Vu0LineToTriangleCollisionCompressedStart\n"
		".set reorder\n"
		:
		: "r" (p0), "r" (p1), "r" (tri)
	);
#else
	CVuVector v0, v1, v2, plane;
	v0.x = tri->v0[0]/128.0f;
	v0.y = tri->v0[1]/128.0f;
	v0.z = tri->v0[2]/128.0f;
	v0.w = tri->v0[3]/128.0f;
	v1.x = tri->v1[0]/128.0f;
	v1.y = tri->v1[1]/128.0f;
	v1.z = tri->v1[2]/128.0f;
	v1.w = tri->v1[3]/128.0f;
	v2.x = tri->v2[0]/128.0f;
	v2.y = tri->v2[1]/128.0f;
	v2.z = tri->v2[2]/128.0f;
	v2.w = tri->v2[3]/128.0f;
	plane.x = tri->plane[0]/4096.0f;
	plane.y = tri->plane[1]/4096.0f;
	plane.z = tri->plane[2]/4096.0f;
	plane.w = tri->plane[3]/128.0f;
	LineToTriangleCollision(p0, p1, &v0, &v1, &v2, &plane); // rouz edit (Claude)
#endif
}

void
SphereToTriangleCollision(const CVuVector *sph,
	const CVuVector *v0, const CVuVector *v1, const CVuVector *v2,
	const CVuVector *plane)
{
#ifdef GTA_PS2
	__asm__ volatile (
		".set noreorder\n"
		"lqc2	vf12, 0x0(%0)\n"
		"lqc2	vf14, 0x0(%1)\n"
		"lqc2	vf15, 0x0(%2)\n"
		"lqc2	vf16, 0x0(%3)\n"
		"lqc2	vf17, 0x0(%4)\n"
		"vcallms	Vu0SphereToTriangleCollisionStart\n"
		".set reorder\n"
		:
		: "r" (sph), "r" (v0), "r" (v1), "r" (v2), "r" (plane)
	);
#else
	float planedist = VuDot(plane, sph) - plane->w;	// VF02 // rouz edit (Claude)
	if(Abs(planedist) > sph->w){ // rouz edit (Claude)
		vi01 = 0;
		return;
	}
	// point on plane
	CVuVector pd = VuScale(plane, planedist); // rouz edit (Claude)
	CVuVector p = VuSub(sph, &pd); // rouz edit (Claude)
	p.w = 0.0f;
	vf01 = p;
	planedist = Abs(planedist);
	// edges
	CVuVector v01 = VuSub(v1, v0); // rouz edit (Claude)
	CVuVector v12 = VuSub(v2, v1); // rouz edit (Claude)
	CVuVector v20 = VuSub(v0, v2); // rouz edit (Claude)
	// VU code calculates normal again for some weird reason...
	// Check sides of point
	//+ rouz edit (Claude)
	CVuVector cross1 = VuCross(VuSub(&p, v0), v01);
	CVuVector cross2 = VuCross(VuSub(&p, v1), v12);
	CVuVector cross3 = VuCross(VuSub(&p, v2), v20);
	//- rouz edit (Claude)
	// Only check relevant directions
	// Delegate the mask of the relevant axes to the C implementation
	int flagmask = General_AxisFlagMask(plane->x, plane->y, plane->z, 0.1f); // rouz edit (Claude)
	int nflags = SignFlags(plane) & flagmask;
	int flags1 = SignFlags(&cross1) & flagmask; // rouz edit (Claude)
	int flags2 = SignFlags(&cross2) & flagmask; // rouz edit (Claude)
	int flags3 = SignFlags(&cross3) & flagmask; // rouz edit (Claude)
	int testcase = 0;
	CVuVector closest = Vu3(0.0f, 0.0f, 0.0f);	// VF04 // rouz edit (Claude)
	if(flags1 == nflags){
		closest = VuAdd(&closest, v2); // rouz edit (Claude)
		testcase++;
	}
	if(flags2 == nflags){
		closest = VuAdd(&closest, v0); // rouz edit (Claude)
		testcase++;
	}
	if(flags3 == nflags){
		closest = VuAdd(&closest, v1); // rouz edit (Claude)
		testcase++;
	}
	if(testcase == 3){
		// inside triangle - dist to plane already checked
		vf02 = *plane; // rouz edit (Claude)
		vf02.w = vf03.x = planedist;
		vi01 = 1;
	}else if(testcase == 1){
		// outside two sides - closest to point opposide inside edge
		vf01 = closest;
		vf02 = VuSub(sph, &closest); // rouz edit (Claude)
		float distSq = VuMagSqr(&vf02); // rouz edit (Claude)
		vi01 = sph->w*sph->w > distSq; // rouz edit (Claude)
		vf03.x = Sqrt(distSq);
		vf02 = VuScale(&vf02, 1.0f/vf03.x); // rouz edit (Claude)
	}else{
		// inside two sides - closest to third edge
		if(flags1 != nflags)
			closest = DistanceBetweenSphereAndLine(sph, v0, &v01); // rouz edit (Claude)
		else if(flags2 != nflags)
			closest = DistanceBetweenSphereAndLine(sph, v1, &v12); // rouz edit (Claude)
		else
			closest = DistanceBetweenSphereAndLine(sph, v2, &v20); // rouz edit (Claude)
		vi01 = sph->w*sph->w > closest.w; // rouz edit (Claude)
		vf01 = closest;
		vf02 = VuSub(sph, &closest); // rouz edit (Claude)
		vf03.x = Sqrt(closest.w);
		vf02 = VuScale(&vf02, 1.0f/vf03.x); // rouz edit (Claude)
	}
#endif
}

void
SphereToTriangleCollisionCompressed(const CVuVector *sph, VuTriangle *tri)
{
#ifdef GTA_PS2
	__asm__ volatile (
		".set noreorder\n"
		"lqc2	vf12, 0x0(%0)\n"
		"lqc2	vf14, 0x0(%1)\n"
		"lqc2	vf15, 0x10(%1)\n"
		"lqc2	vf16, 0x20(%1)\n"
		"lqc2	vf17, 0x30(%1)\n"
		"vcallms	Vu0SphereToTriangleCollisionCompressedStart\n"
		".set reorder\n"
		:
		: "r" (sph), "r" (tri)
	);
#else
	CVuVector v0, v1, v2, plane;
	v0.x = tri->v0[0]/128.0f;
	v0.y = tri->v0[1]/128.0f;
	v0.z = tri->v0[2]/128.0f;
	v0.w = tri->v0[3]/128.0f;
	v1.x = tri->v1[0]/128.0f;
	v1.y = tri->v1[1]/128.0f;
	v1.z = tri->v1[2]/128.0f;
	v1.w = tri->v1[3]/128.0f;
	v2.x = tri->v2[0]/128.0f;
	v2.y = tri->v2[1]/128.0f;
	v2.z = tri->v2[2]/128.0f;
	v2.w = tri->v2[3]/128.0f;
	plane.x = tri->plane[0]/4096.0f;
	plane.y = tri->plane[1]/4096.0f;
	plane.z = tri->plane[2]/4096.0f;
	plane.w = tri->plane[3]/128.0f;
	SphereToTriangleCollision(sph, &v0, &v1, &v2, &plane); // rouz edit (Claude)
#endif
}
#endif