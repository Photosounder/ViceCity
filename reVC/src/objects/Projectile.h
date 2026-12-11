#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CProjectile CProjectile;
#endif // rouz edit (Claude)

#include "Object.h"

#ifdef __cplusplus // rouz edit (Claude)
class CProjectile;
extern "C" void Projectile_Init(CProjectile *projectile, int32 model); // rouz edit (Claude)
class CProjectile : public CObject
{
public:
	CProjectile(int32 model) : CObject() { m_entClass = ENTCLASS_PROJECTILE; Projectile_Init(this, model); } // rouz edit (Claude)
};
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points: construction and destruction in place, and the projectile as an object
#ifdef __cplusplus
extern "C" {
#endif
void Projectile_Construct(CProjectile *projectile, int32 model);
void Projectile_Destruct(CProjectile *projectile);
void Projectile_Init(CProjectile *projectile, int32 model);
CObject *Projectile_AsObject(CProjectile *projectile);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
