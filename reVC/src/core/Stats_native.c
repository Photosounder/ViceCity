//+ rouz edit (Claude)
// Player, game, menu and font reads for the statistics, formerly Stats.cpp
#include "common.h"
#include "Stats_backend.h"
#include "World.h"
#include "PlayerInfo.h"
#include "Game.h"
#include "Font.h"
#include "Frontend.h"

int32_t Stats_BackendMoney(void)
{
	return World_Players[World_PlayerInFocus].m_nMoney;
}
int32_t Stats_BackendVisibleMoney(void)
{
	return World_Players[World_PlayerInFocus].m_nVisibleMoney;
}
bool Stats_BackendNastyGame(void)
{
	return Game_nastyGame;
}
CPlayerInfo *Stats_BackendPlayerInfo(void)
{
	return &World_Players[World_PlayerInFocus];
}
int32_t Stats_BackendCollectedPackages(CPlayerInfo *player)
{
	return player->m_nCollectedPackages;
}
int32_t Stats_BackendTotalPackages(CPlayerInfo *player)
{
	return player->m_nTotalPackages;
}
int32_t Stats_BackendLanguage(void)
{
	return Frontend_GetPrefsLanguage();
}
bool Stats_BackendJapanese(void)
{
#ifdef MORE_LANGUAGES
	return Font_IsJapanese();
#else
	return false;
#endif
}
void Stats_BackendFilter(uint16_t *text)
{
	Font_FilterOutTokensFromString(text);
}
void Stats_BackendAssertFailed(const char *expression, const char *file, unsigned line, const char *function)
{
	re3_assert(expression, file, line, function);
}
//- rouz edit (Claude)
