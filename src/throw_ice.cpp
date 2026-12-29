/*
 * mod-tofu-quest-tweaks (Tofu Worldview): Hot and Cold (quest 12981), The Storm Peaks
 *
 * The Essence of Ice (item 42246) casts Throw Ice (56099) on one random Smoldering Scrap Bunny (30169, the invisible target on each scrap) within the spell's radius. The ice flies at 10 yards per second, and the bunny leaves 5 s after the hit (stock SmartAI).
 * Stock: a bunny that already has ice on its way, or was already hit, stays a valid target until it leaves, so an essence thrown soon after another can go to the same scrap.
 * This spell script, spell_tofu_throw_ice, reserves the bunny each throw picks for ReserveTime, for every caster, and picks only among bunnies that are not reserved. With none in range the cast fails before the essence is used up. The flight, the hit, and everything after it stay stock.
 * Custom SQL outside this module binds spell_script_names 56099 to this script; without that row nothing here runs.
 *
 * Written against mod-playerbots/azerothcore-wotlk 020e207.
 */

#include "Containers.h"
#include "Creature.h"
#include "GameTime.h"
#include "ObjectGuid.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include <list>
#include <mutex>
#include <unordered_map>

namespace
{
    constexpr uint32 NpcSmolderingScrapBunny = 30169;

    // Longer than the longest flight (about 3 s) plus the 5 s a hit bunny stays, and far shorter than its 300 s respawn.
    constexpr Milliseconds ReserveTime = 10s;

    // Bunny to the game time its reservation ends. Maps can update on different threads, so every access holds the mutex.
    std::unordered_map<ObjectGuid, Milliseconds> reservedBunnies;
    std::mutex reservedBunniesMutex;

    bool IsReserved(ObjectGuid guid)
    {
        std::lock_guard<std::mutex> guard(reservedBunniesMutex);
        auto const itr = reservedBunnies.find(guid);
        return itr != reservedBunnies.end() && itr->second > GameTime::GetGameTimeMS();
    }

    void Reserve(ObjectGuid guid)
    {
        Milliseconds const now = GameTime::GetGameTimeMS();
        std::lock_guard<std::mutex> guard(reservedBunniesMutex);
        std::erase_if(reservedBunnies, [now](auto const& entry) { return entry.second <= now; });
        reservedBunnies[guid] = now + ReserveTime;
    }
}

class spell_tofu_throw_ice : public SpellScript
{
    PrepareSpellScript(spell_tofu_throw_ice);

    // The same range rule as the core's area search for this target type: 2D distance, plus the bunny's combat reach.
    SpellCastResult CheckFreshScrap()
    {
        Unit* caster = GetCaster();
        if (!caster || _target)
            return SPELL_CAST_OK;

        float const radius = GetSpellInfo()->Effects[EFFECT_0].CalcRadius(caster);
        std::list<Creature*> bunnies;
        caster->GetCreatureListWithEntryInGrid(bunnies, NpcSmolderingScrapBunny, radius * 2.0f);
        for (Creature* bunny : bunnies)
            if (bunny->IsAlive() && caster->CanSeeOrDetect(bunny, true) && bunny->GetExactDist2d(caster) <= radius + bunny->GetCombatReach() && !IsReserved(bunny->GetGUID()))
                return SPELL_CAST_OK;

        return SPELL_FAILED_BAD_IMPLICIT_TARGETS;
    }

    void PickFreshScrap(std::list<WorldObject*>& targets)
    {
        // A second selection in the same cast keeps the first pick.
        targets.remove_if([this](WorldObject* target) { return _target ? target->GetGUID() != _target : IsReserved(target->GetGUID()); });
        if (targets.empty())
            return;

        WorldObject* pick = Acore::Containers::SelectRandomContainerElement(targets);
        targets.clear();
        targets.push_back(pick);
        _target = pick->GetGUID();
        Reserve(_target);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_tofu_throw_ice::CheckFreshScrap);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tofu_throw_ice::PickFreshScrap, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }

    ObjectGuid _target;
};

void AddSC_tofu_throw_ice()
{
    RegisterSpellScript(spell_tofu_throw_ice);
}
