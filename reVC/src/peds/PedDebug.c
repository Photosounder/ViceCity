//+ rouz edit (Claude)
// The ped debug display, in C
#include "common.h"
#ifndef MASTER
#include <stdio.h>
#include "main.h"
#include "Camera.h"
#include "Font.h"
#include "FontText.h"
#include "Ped.h"
#include "PedStates.h"
#include "PedType.h"
#include "Sprite.h"
#include "SharedText.h"
#include "RwHelper.h"
#include "Physical.h"
#include "EntityLayout.h"

#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

static char ObjectiveText[][28] = {
	"No Obj",
	"Wait on Foot",
	"Wait on Foot for cop",
	"Flee on Foot Till Safe",
	"Guard Spot",
	"Guard Area",
	"Wait in Car",
	"Wait in Car then Getout",
	"Kill Char on Foot",
	"Kill Char Any Means",
	"Flee Char on Foot Till Safe",
	"Flee Char on Foot Always",
	"GoTo Char on Foot",
	"GoTo Char on Foot walking",
	"Hassle char",
	"Follow Char in Formation",
	"Leave Car",
	"Enter Car as Passenger",
	"Enter Car as Driver",
	"Follow Car in Car",
	"Fire at Obj from Vehicle",
	"Destroy Obj",
	"Destroy Car",
	"GoTo Area Any Means",
	"GoTo Area on Foot",
	"Run to Area",
	"GoTo Area in Car",
	"Follow Car on Foot Woffset",
	"Guard Attack",
	"Set Leader",
	"Follow Route",
	"Solicit vehicle",
	"Take Taxi",
	"Catch Train",
	"Buy IceCream",
	"Steal Any Car",
	"Steal any mission car",
	"Mug Char",
	"Lv car die",
	"Goto seat",
	"Goto atm",
	"Flee car",
	"Sunbathe",
	"Goto bus stop",
	"Goto pizza",
	"Goto shelter",
	"Aim gun at",
	"Wander",
	"Wait on foot at shltr",
	"Sprint to area",
	"Kill char on boat",
	"Solicit ped",
	"Wait at bus stop",
	"Goto ice cream van foot",
	"Wait foot icecream van"
};

static char StateText[][18] = {
	"None",
	"Idle",
	"Look Entity",
	"Look Heading",
	"Wander Range",
	"Wander Path",
	"Seek Pos",
	"Seek Entity",
	"Flee Pos",
	"Flee Entity",
	"Pursue",
	"Follow Path",
	"Sniper Mode",
	"Rocket Mode",
	"Dummy",
	"Pause",
	"Attack",
	"Fight",
	"Face Phone",
	"Make Call",
	"Chat",
	"Mug",
	"AimGun",
	"AI Control",
	"Seek Car",
	"Seek InBoat",
	"Follow Route",
	"C.P.R.",
	"Solicit",
	"Buy IceCream",
	"Investigate",
	"Step away",
	"On Fire",
	"Bathe",
	"Flash",
	"Jog",
	"Answer mobile",
	"Hang out",
	"STATES_NO_AI",
	"Abseil",
	"Sit",
	"Jump",
	"Fall",
	"GetUp",
	"Stagger",
	"Dive away",
	"STATES_NO_ST",
	"Enter Train",
	"Exit Train",
	"Arrest Plyr",
	"Driving",
	"Passenger",
	"Taxi Passngr",
	"Open Door",
	"Die",
	"Dead",
	"CarJack",
	"Drag fm Car",
	"Enter Car",
	"Steal Car",
	"Exit Car",
	"Hands Up",
	"Arrested",
	"Deply stgr"
};

static char PersonalityTypeText[][18] = {
	"Player",
	"Cop",
	"Medic",
	"Fireman",
	"Gang 1",
	"Gang 2",
	"Gang 3",
	"Gang 4",
	"Gang 5",
	"Gang 6",
	"Gang 7",
	"Street Guy",
	"Suit Guy",
	"Sensible Guy",
	"Geek Guy",
	"Old Guy",
	"Tough Guy",
	"Street Girl",
	"Suit Girl",
	"Sensible Girl",
	"Geek Girl",
	"Old Girl",
	"Tough Girl",
	"Tramp",
#ifdef FIX_BUGS // there's male and female ones
	"Tramp",
#endif
	"Tourist",
	"Prostitute",
	"Criminal",
	"Busker",
	"Taxi Driver",
	"Psycho",
	"Steward",
	"Sports Fan",
};

static char WaitStateText[][16] = {
	"No Wait",
	"Traffic Lights",
	"Pause CrossRoad",
	"Look CrossRoad",
	"Look Ped",
	"Look Shop",
	"Look Accident",
	"FaceOff Gang",
	"Double Back",
	"Hit Wall",
	"Turn 180deg",
	"Surprised",
	"Ped Stuck",
	"Look About",
	"Play Duck",
	"Play Cower",
	"Play Taxi",
	"Play HandsUp",
	"Play HandsCower",
	"Play Chat",
	"Finish Flee",
	"Sit down",
	"Sit down rvrs",
	"Sit up",
	"Sit idle",
	"Use atm",
	"Sunbth pre",
	"Sunbth down",
	"Sunbth idle",
	"Riot",
	"Fast fall",
	"Bomber",
	"Stripper",
	"Ground attack",
	"Lance sitting",
	"Handsup simple"
};

int nDisplayDebugInfo = 0;

void
Ped_SwitchDebugDisplay(void)
{
	if (++nDisplayDebugInfo > 2)
		nDisplayDebugInfo = 0;
}

int
Ped_GetDebugDisplay(void)
{
	return nDisplayDebugInfo;
}

void
Ped_DebugRenderOnePedText(CEntity *ped)
{
	const CMatrixData *m = &Entity_GetPlaceable(ped)->m_matrix;
	CPedData *pd = PED(ped);
	CVector cam;
	float dx, dy, dz;
	Camera_GetPosition(&cam);
	dx = m->px - cam.x;
	dy = m->py - cam.y;
	dz = m->pz - cam.z;
	if (dx*dx + dy*dy + dz*dz < sq(30.0f)) {
		float width, height;
		RwV3d screenCoords;
		CVector bitAbove;
		bitAbove.x = m->px;
		bitAbove.y = m->py;
		bitAbove.z = m->pz;
		bitAbove.z += 2.0f;
		if (Sprite_CalcScreenCoors(Sprite_VectorRef(&bitAbove.x, &bitAbove.y, &bitAbove.z), Sprite_VectorOut(&screenCoords.x, &screenCoords.y, &screenCoords.z), &width, &height, true)) {
			float lineHeight = SCREEN_SCALE_Y(Min(height / 100.0f, 0.7f) * 22.0f);
			float xScale, yScale;
			CRGBA yellow = { .r = 255, .g = 255, .b = 0, .a = 255 };

			DefinedState();
			Font_SetPropOn();
			Font_SetBackgroundOn();

			// Originally both of them were being divided by 60.0f.
			xScale = Min(width / 240.0f, 0.7f);
			yScale = Min(height / 80.0f, 0.7f);

			Font_SetScale(SCREEN_SCALE_X(xScale), SCREEN_SCALE_Y(yScale));
			Font_SetCentreOn();
			Font_SetCentreSize(SCREEN_WIDTH);
			Font_SetJustifyOff();
			Font_SetColor(yellow);
			Font_SetBackGroundOnlyTextOn();
			Font_SetFontStyle(1);
			AsciiToUnicode(StateText[pd->m_nPedState], gUString);
			Font_PrintString(screenCoords.x, screenCoords.y, gUString);
			AsciiToUnicode(ObjectiveText[pd->m_objective], gUString);
			Font_PrintString(screenCoords.x, screenCoords.y + lineHeight, gUString);
			AsciiToUnicode(PersonalityTypeText[pd->m_pedStats->m_type], gUString);
			Font_PrintString(screenCoords.x, screenCoords.y + 2 * lineHeight, gUString);
			AsciiToUnicode(WaitStateText[pd->m_nWaitState], gUString);
			Font_PrintString(screenCoords.x, screenCoords.y + 3 * lineHeight, gUString);
			if (pd->m_nPedState == PED_SEEK_POS || pd->m_nPedState == PED_SEEK_ENTITY) {
				sprintf(gString, "Safe distance to target: %.2f", pd->m_distanceToCountSeekDone);
				AsciiToUnicode(gString, gUString);
				Font_PrintString(screenCoords.x, screenCoords.y + 4 * lineHeight, gUString);
			}
			DefinedState();
		}
	}
}
#endif
//- rouz edit (Claude)
