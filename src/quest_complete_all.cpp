/*
 * mod-tofu-quest-tweaks (Tofu Worldview): .quest complete all [name]
 *
 * GM command that runs the stock ".quest complete <id> <name>" for every incomplete quest in the target's quest log, so items, credit, reputation, and money behave exactly as the stock command does. Failed and already complete quests are skipped, and nothing is turned in.
 * The target is the named character, else the selected player, else yourself. An offline character is read from its last saved quest status, without the quests on its quest shelf.
 * The command needs GM level 2, the level the command table gives .quest complete.
 * Stock gives no error when a required item does not fit in the bags, so the command reports each quest left short of items.
 *
 * Written against mod-playerbots/azerothcore-wotlk 020e207.
 */

#include "Chat.h"
#include "CommandScript.h"
#include "DatabaseEnv.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "StringFormat.h"
#include <string>
#include <vector>

using namespace Acore::ChatCommands;

namespace
{
    std::vector<uint32> IncompleteQuests(PlayerIdentifier const& target)
    {
        std::vector<uint32> quests;

        if (Player* player = target.GetConnectedPlayer())
        {
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            {
                uint32 quest = player->GetQuestSlotQuestId(slot);
                if (quest && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                    quests.push_back(quest);
            }
        }
        else
        {
            uint32 const guid = target.GetGUID().GetCounter();
            std::string query = Acore::StringFormat("SELECT quest FROM character_queststatus WHERE guid = {} AND status = {}", guid, uint32(QUEST_STATUS_INCOMPLETE));

            // mod-tofu-quest-shelf keeps a shelved quest's status without a log slot. Its table is checked for first, because a query on a missing table stops the server.
            if (CharacterDatabase.Query("SHOW TABLES LIKE 'tofu_quest_shelf'"))
                query += Acore::StringFormat(" AND quest NOT IN (SELECT quest FROM tofu_quest_shelf WHERE guid = {})", guid);

            if (QueryResult result = CharacterDatabase.Query(query))
            {
                do
                {
                    quests.push_back((*result)[0].Get<uint32>());
                } while (result->NextRow());
            }
        }

        return quests;
    }

    bool LacksRequiredItems(Player const& player, Quest const& quest)
    {
        for (uint8 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
        {
            if (quest.RequiredItemId[i] && player.GetItemCount(quest.RequiredItemId[i], true) < quest.RequiredItemCount[i])
                return true;
        }

        return false;
    }
}

class tofu_quest_complete_all_commandscript : public CommandScript
{
public:
    tofu_quest_complete_all_commandscript() : CommandScript("tofu_quest_complete_all_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable commandTable =
        {
            { "quest complete all", HandleQuestCompleteAll, SEC_GAMEMASTER, Console::Yes },
        };
        return commandTable;
    }

    static bool HandleQuestCompleteAll(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        if (!target)
            target = PlayerIdentifier::FromTargetOrSelf(handler);

        if (!target)
        {
            handler->SendErrorMessage(LANG_PLAYER_NOT_FOUND);
            return false;
        }

        Player* player = target->GetConnectedPlayer();

        // A character on a loading screen is not "connected" here, and writing its saved status would be undone by its next save.
        if (!player && ObjectAccessor::FindConnectedPlayer(target->GetGUID()))
        {
            handler->SendErrorMessage("{} is on a loading screen. Try again in a moment.", target->GetName());
            return false;
        }

        uint32 completed = 0;
        std::vector<uint32> const quests = IncompleteQuests(*target);

        for (uint32 quest : quests)
        {
            // Completing one quest can complete a later one, which the stock command must not run on again.
            if (player && player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE)
            {
                ++completed;
                continue;
            }

            TryExecuteCommand(*handler, Acore::StringFormat("quest complete {} {}", quest, target->GetName()));
            if (!handler->HasSentErrorMessage())
                ++completed;
        }

        if (player)
        {
            for (uint32 id : quests)
            {
                Quest const* quest = sObjectMgr->GetQuestTemplate(id);
                if (quest && player->GetQuestStatus(id) == QUEST_STATUS_COMPLETE && LacksRequiredItems(*player, *quest))
                    handler->PSendSysMessage("{} ({}) is missing required items. Free bag space, then run .quest complete {}.", quest->GetTitle(), id, id);
            }
        }

        handler->PSendSysMessage("Completed {} of {} incomplete quests for {}.", completed, quests.size(), target->GetName());
        handler->SetSentErrorMessage(false);
        return true;
    }
};

void AddSC_tofu_quest_complete_all()
{
    new tofu_quest_complete_all_commandscript();
}
