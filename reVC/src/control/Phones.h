//+ rouz edit (ChatGPT)
#pragma once
typedef struct CPhoneInfo CPhoneInfo;
typedef struct CAnimBlendAssociation CAnimBlendAssociation;

#include "Physical.h"

struct CAnimBlendAssociation;

#include "PhoneData.h"

VALIDATE_SIZE(CPhone, 0x34);

#include "PhoneInfoData.h"

//+ rouz edit (Claude)
// CPhoneInfo's implementation, in Phones.c
void PhoneInfo_Update(CPhoneInfoData *info);
int PhoneInfo_FindNearestFreePhone(CPhoneInfoData *info, CVector *pos);
bool PhoneInfo_PhoneAtThisPosition(CPhoneInfoData *info, float x, float y);
bool PhoneInfo_HasMessageBeenDisplayed(CPhoneInfoData *info, int phoneId);
bool PhoneInfo_IsMessageBeingDisplayed(CPhoneInfoData *info, int phoneId);
void PhoneInfo_Load(CPhoneInfoData *info, uint8 *buf, uint32 size);
void PhoneInfo_Save(CPhoneInfoData *info, uint8 *buf, uint32 *size);
void PhoneInfo_SetPhoneMessage(CPhoneInfoData *info, int phoneId, wchar *msg1, wchar *msg2, wchar *msg3, wchar *msg4, wchar *msg5, wchar *msg6, bool repeatedly);
int PhoneInfo_GrabPhone(CPhoneInfoData *info, float xPos, float yPos);
void PhoneInfo_Initialise(CPhoneInfoData *info);
void PhoneInfo_Shutdown(CPhoneInfoData *info);
void PhonePutDownCB(CAnimBlendAssociation *assoc, void *arg);
void PhonePickUpCB(CAnimBlendAssociation *assoc, void *arg);

extern CPhoneInfoData gPhoneInfo;
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
