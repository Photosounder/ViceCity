//+ rouz edit (ChatGPT)
#pragma once

#ifdef __cplusplus // rouz edit (Claude)
class CEntity;
class CVector;
#endif // rouz edit (Claude)

#include "ExplosionTypes.h"
#include "Explosion_access.h"
#include <stdint.h> // rouz edit (ChatGPT)

//+ rouz edit (Claude)
// The C++ form of adding an explosion, over the C entry that takes the position as a pointer and a point reference
#include "CollisionVector.h"
#ifdef __cplusplus
extern "C"
#endif
bool Explosion_AddNative(CEntity *victim,CEntity *creator,enum eExplosionType type,const CVector *nativePosition,CollisionPointRef position,uint32_t lifetime,bool makeSound,float overrideRadius);
#ifdef __cplusplus
#ifdef SIMPLER_MISSIONS
static inline bool Explosion_AddExplosion(CEntity *explodingEntity, CEntity *culprit, eExplosionType type, const CVector &pos, uint32 lifetime, bool makeSound = true, float radius = -1.0f)
{
	return Explosion_AddNative(explodingEntity, culprit, type, &pos, COLLISION_POINT_REF(pos), lifetime, makeSound, radius);
}
#else
static inline bool Explosion_AddExplosion(CEntity *explodingEntity, CEntity *culprit, eExplosionType type, const CVector &pos, uint32 lifetime, bool makeSound = true)
{
	return Explosion_AddNative(explodingEntity, culprit, type, &pos, COLLISION_POINT_REF(pos), lifetime, makeSound, -1.0f);
}
#endif
#endif
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
