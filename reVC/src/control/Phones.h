//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPhoneInfo CPhoneInfo;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CAnimBlendAssociation CAnimBlendAssociation;
#endif // rouz edit (Claude)

#include "Physical.h"

#ifdef __cplusplus // rouz edit (Claude)
class CPed;
#endif // rouz edit (Claude)
struct CAnimBlendAssociation;

#include "PhoneData.h"

#ifdef __cplusplus // rouz edit (Claude)
class CPhone : public CPhoneData
{
public:

	CPhone() { }
	~CPhone() { }
};
#endif // rouz edit (Claude)

VALIDATE_SIZE(CPhone, 0x34);

#include "PhoneInfoData.h"

//+ rouz edit (Claude)
// CPhoneInfo's implementation, in Phones.c
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CPhoneInfo : public CPhoneInfoData {
public:
	CPhoneInfo() { }
	~CPhoneInfo() { }

	int FindNearestFreePhone(CVector *pos) { return PhoneInfo_FindNearestFreePhone(this, pos); }
	bool PhoneAtThisPosition(CVector pos) { return PhoneInfo_PhoneAtThisPosition(this, pos.x, pos.y); }
	bool HasMessageBeenDisplayed(int phoneId) { return PhoneInfo_HasMessageBeenDisplayed(this, phoneId); }
	bool IsMessageBeingDisplayed(int phoneId) { return PhoneInfo_IsMessageBeingDisplayed(this, phoneId); }
	void Load(uint8 *buf, uint32 size) { PhoneInfo_Load(this, buf, size); }
	void Save(uint8 *buf, uint32 *size) { PhoneInfo_Save(this, buf, size); }
	void SetPhoneMessage_JustOnce(int phoneId, wchar *msg1, wchar *msg2, wchar *msg3, wchar *msg4, wchar *msg5, wchar *msg6) {
		PhoneInfo_SetPhoneMessage(this, phoneId, msg1, msg2, msg3, msg4, msg5, msg6, false);
	}
	void SetPhoneMessage_Repeatedly(int phoneId, wchar *msg1, wchar *msg2, wchar *msg3, wchar *msg4, wchar *msg5, wchar *msg6) {
		PhoneInfo_SetPhoneMessage(this, phoneId, msg1, msg2, msg3, msg4, msg5, msg6, true);
	}
	int GrabPhone(float xPos, float yPos) { return PhoneInfo_GrabPhone(this, xPos, yPos); }
	void Initialise(void) { PhoneInfo_Initialise(this); }
	void Shutdown(void) { PhoneInfo_Shutdown(this); }
	void Update(void) { PhoneInfo_Update(this); }
};
static_assert(sizeof(CPhoneInfo) == sizeof(CPhoneInfoData), "CPhoneInfo C layout");
extern "C" CPhoneInfo gPhoneInfo;
#else
extern CPhoneInfoData gPhoneInfo;
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
