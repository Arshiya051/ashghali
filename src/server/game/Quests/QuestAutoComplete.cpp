/*
 * QuestAutoComplete.cpp
 * ------------------------------------------------------------------
 * Put this file in:   src/server/game/Quests/QuestAutoComplete.cpp
 *
 * HOW TO USE:
 *   1) Add the IDs of your bugged quests in the list below.
 *   2) Recompile the server (worldserver).
 *   3) In game: when a player ACCEPTS one of these quests it is
 *      instantly force-completed and can be handed in. Quests the
 *      player already had are completed on next LOGIN.
 * ------------------------------------------------------------------
 */

#include "QuestAutoComplete.h"
#include "Player.h"
#include "QuestDef.h"
#include "ObjectMgr.h"
#include "ReputationMgr.h"
#include "DBCStores.h"
#include "Item.h"
#include <unordered_set>

namespace
{
    // ================================================================
    //  ============>   EDIT HERE: BUGGED QUEST IDs   <============
    //  Add one quest ID per line. Keep the trailing comma.
    //  Lines starting with // are ignored (comments).
    //  Recompile after changing this list.
    // ================================================================
    std::unordered_set<uint32> const& GetManagedSet()
    {
        static std::unordered_set<uint32> const managed =
        {
            26501,
            28034,
            28052,
            25473,
            24502,
            24503,
            28414,
            5169,
            10866,
            12084,
            12083,
            12107,
            12110,
            922,
            13527,
            13882,
            13925,
            13891,
            13537,
            26311,
            28488,
            26591,
            11284,
            26178,
            11960,
            26710,
            28488,
            28873,
            28875,
            27747,
            28872,
            27750,
            26697,
            26591,
            28815,
            25158,
            25105,
            29333,
            27203,
            26755,
            26830,
            26388,
            28849,
            25760,
            25957,
            26314,
            25155,
            25161,
            25154,
            25160,
	        12701,
            26736,
            10814,
            29194,
            11969,
            29225,
            13878,
             5041,
             872,
             29326,
             26630,
             29335,
             29327,
			 29336,
			 26375,
			 14246,
            13949,
            13963,
			13975,
			905,
			13988,
            14063,
                   14034,
                  14046,
           26769,
            863,
                   13613,
        29134,
          29193,
           // 34567,
        };
        return managed;
    }
    // ================================================================

    // Full force-complete, mirrors the GM command ".quest complete".
    void DoForceComplete(Player* player, Quest const* quest)
    {
        uint32 const questId = quest->GetQuestId();

        // 1) Give any required turn-in items the player is missing.
        for (uint8 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
        {
            uint32 itemId = quest->RequiredItemId[i];
            uint32 reqCount = quest->RequiredItemCount[i];
            if (!itemId || !reqCount)
                continue;

            uint32 have = player->GetItemCount(itemId, true);
            if (have >= reqCount)
                continue;

            uint32 toAdd = reqCount - have;
            ItemPosCountVec dest;
            if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, toAdd) == EQUIP_ERR_OK)
                if (Item* item = player->StoreNewItem(dest, itemId, true))
                    player->SendNewItem(item, toAdd, true, false);
        }

        // 2) Credit all creature kills / gameobject uses.
        for (uint8 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            int32 reqNpcOrGo = quest->RequiredNpcOrGo[i];
            uint32 reqCount = quest->RequiredNpcOrGoCount[i];
            if (!reqNpcOrGo || !reqCount)
                continue;

            if (reqNpcOrGo > 0) // creature
            {
                if (CreatureTemplate const* cInfo = sObjectMgr->GetCreatureTemplate(reqNpcOrGo))
                    for (uint32 z = 0; z < reqCount; ++z)
                        player->KilledMonster(cInfo, 0);
            }
			else // gameobject (stored as a negative entry)
			{
				for (uint32 z = 0; z < reqCount; ++z)
					player->CastedCreatureOrGO(uint32(-reqNpcOrGo), 0, 0);
			}
        }

        // 3) Satisfy a reputation objective, if any.
        if (uint32 repFaction = quest->GetRepObjectiveFaction())
        {
            uint32 repValue = quest->GetRepObjectiveValue();
            if (player->GetReputationMgr().GetReputation(repFaction) < int32(repValue))
                if (FactionEntry const* factionEntry = sFactionStore.LookupEntry(repFaction))
                    player->GetReputationMgr().SetReputation(factionEntry, repValue);
        }

        // 4) Take any required money.
        int32 reqOrRewMoney = quest->GetRewOrReqMoney();
        if (reqOrRewMoney < 0)
            player->ModifyMoney(-reqOrRewMoney);

        // 5) Mark the quest COMPLETE so the player can hand it in.
        player->CompleteQuest(questId);
    }
}

bool QuestAutoComplete::IsManagedQuest(uint32 questId)
{
    std::unordered_set<uint32> const& managed = GetManagedSet();
    return managed.find(questId) != managed.end();
}

void QuestAutoComplete::TryForceComplete(Player* player, Quest const* quest)
{
    if (!player || !quest)
        return;
    if (!IsManagedQuest(quest->GetQuestId()))
        return;
    DoForceComplete(player, quest);
}

void QuestAutoComplete::CompleteManagedQuestsInLog(Player* player)
{
    if (!player)
        return;

    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = player->GetQuestSlotQuestId(slot);
        if (!questId || !IsManagedQuest(questId))
            continue;

        // Only touch quests that are accepted but not yet complete/rewarded.
        if (player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            continue;

        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            DoForceComplete(player, quest);
    }
}
