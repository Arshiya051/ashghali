/*
 * QuestAutoComplete.h
 * ------------------------------------------------------------------
 * Auto-completes "bugged" / broken quests so a player can turn them in
 * right after accepting them.
 *
 * Put this file in:   src/server/game/Quests/QuestAutoComplete.h
 *
 * You edit the quest ID list in QuestAutoComplete.cpp (see the big
 * "EDIT HERE" banner there), then recompile the server.
 * ------------------------------------------------------------------
 */

#ifndef TRINITY_QUEST_AUTOCOMPLETE_H
#define TRINITY_QUEST_AUTOCOMPLETE_H

#include "Define.h"

class Player;
class Quest;

namespace QuestAutoComplete
{
    // True if 'questId' is in the managed (bugged) list.
    bool IsManagedQuest(uint32 questId);

    // If 'quest' is managed, fully force-completes it for 'player'
    // (adds required items, sets kill/GO credit, reputation and money)
    // and marks it COMPLETE so it can be handed in. Call on quest accept.
    void TryForceComplete(Player* player, Quest const* quest);

    // Scans the player's quest log and force-completes every managed
    // quest that is still incomplete. Call on login (handles quests the
    // player already had before the fix was applied).
    void CompleteManagedQuestsInLog(Player* player);
}

#endif // TRINITY_QUEST_AUTOCOMPLETE_H
