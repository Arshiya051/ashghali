/*
 * quest_autocomplete.cpp
 * ------------------------------------------------------------------
 * Put this file in:   src/server/scripts/Custom/quest_autocomplete.cpp
 *
 * This hooks player LOGIN and force-completes any managed (bugged)
 * quest the player already has in their log. The ACCEPT trigger is
 * wired directly in Player::AddQuest (see the install instructions).
 *
 * Remember to register AddSC_quest_autocomplete() in
 * src/server/scripts/Custom/custom_script_loader.cpp
 * ------------------------------------------------------------------
 */

#include "ScriptMgr.h"
#include "Player.h"
#include "QuestAutoComplete.h"

class quest_autocomplete_player : public PlayerScript
{
public:
    quest_autocomplete_player() : PlayerScript("quest_autocomplete_player") { }

    // NOTE: if your source declares OnLogin as
    //   void OnLogin(Player* player, bool firstLogin)
    // just add the ", bool /*firstLogin*/" parameter below.
    void OnLogin(Player* player) override
    {
        QuestAutoComplete::CompleteManagedQuestsInLog(player);
    }
};

void AddSC_quest_autocomplete()
{
    new quest_autocomplete_player();
}
