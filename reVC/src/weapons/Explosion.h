//+ rouz edit (ChatGPT)
#pragma once

#include "ExplosionTypes.h"
#include "Explosion_access.h"
#include <stdint.h> // rouz edit (ChatGPT)

//+ rouz edit (Claude)
// The C++ form of adding an explosion, over the C entry that takes the position as a pointer and a point reference
#include "CollisionVector.h"
bool Explosion_AddNative(CEntity *victim,CEntity *creator,enum eExplosionType type,const CVector *nativePosition,CollisionPointRef position,uint32_t lifetime,bool makeSound,float overrideRadius);
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
