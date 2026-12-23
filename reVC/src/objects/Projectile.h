#pragma once
typedef struct CProjectile CProjectile;

#include "Object.h"

//+ rouz edit (Claude)
// C entry points: construction and destruction in place, and the projectile as an object
void Projectile_Construct(CProjectile *projectile, int32 model);
void Projectile_Destruct(CProjectile *projectile);
void Projectile_Init(CProjectile *projectile, int32 model);
CObject *Projectile_AsObject(CProjectile *projectile);
//- rouz edit (Claude)
