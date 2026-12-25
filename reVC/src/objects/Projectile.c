//+ rouz edit (Claude)
// CProjectile, formerly Projectile.cpp (its placement construction is in EntityDispatch.c)
#include "common.h"
#include "Physical.h"
#include "ObjectLayout.h"
#include "Projectile.h"

// The body of CProjectile(int32 model)
void
Projectile_Init(CProjectile *projectile, int32 model)
{
	CObjectStruct *o = (CObjectStruct*)projectile;
	CPhysicalData *ph = &o->base.physical;

	ph->m_fMass = 1.0f;
	ph->m_fTurnMass = 1.0f;
	ph->m_fAirResistance = 0.99999f;
	ph->m_fElasticity = 0.75f;
	ph->m_fBuoyancy = GTA_GRAVITY * ph->m_fMass * 0.1f; // rouz edit (Claude)
	o->base.base.entity.bExplosionProof = true;
	Entity_SetModelIndex((CEntity*)projectile, model);
	o->object.ObjectCreatedBy = MISSION_OBJECT;
}

CObject *
Projectile_AsObject(CProjectile *projectile)
{
	return (CObject *)projectile;
}
//- rouz edit (Claude)
