/*
* Duel Reset for WoWSource434_V10 (Cataclysm 4.3.4)
* Based on the original DeathCore DuelResetCooldown script.
*
* Resets player powers and spell cooldowns when a duel ends,
* without restricting the reset to specific maps or areas.
*/

#include "ScriptPCH.h"
#include "Config.h"

namespace
{
	void ResetDuelPlayer(Player* player)
	{
		if (!player)
			return;

		// Restore class resources (mana, energy, rage, runic power, etc.).
		player->ResetAllPowers();

		// Clear ordinary spell cooldowns. This API is used by 4.3.4-era
		// TrinityCore-derived cores and clears more than arena-only CDs.
		player->RemoveAllSpellCooldown();

		// Also clear arena-specific cooldowns and active pet cooldowns.
		player->RemoveArenaSpellCooldowns(true);
	}
}

class DuelResetCooldown : public PlayerScript
{
public:
	DuelResetCooldown() : PlayerScript("DuelResetCooldown") { }

	void OnDuelEnd(Player* winner, Player* loser, DuelCompleteType /*type*/)
	{
		// Keep the existing worldserver.conf switch.
		if (!ConfigMgr::GetIntDefault("DuelResetCooldown.Enable", 1))
			return;

		// The callback is independent of map/area; both participants are reset.
		ResetDuelPlayer(winner);
		ResetDuelPlayer(loser);
	}
};

void AddSC_DuelReset()
{
	new DuelResetCooldown();
}
