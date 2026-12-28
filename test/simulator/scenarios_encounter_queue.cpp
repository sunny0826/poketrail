#include "driver.hpp"
#include "progression_support.hpp"
#include "../support/rendered_text.hpp"

namespace simulator { namespace e2e {
namespace {
void resolveEncounter(Driver& d) {
  d.homeMenu();
  d.select(MenuItem::Encounter);
  d.until([&] { return d.screen().page == Page::Encounter; }, 4000, "encounter page opens");
  d.select(0);
  d.until([&] { return d.screen().page == Page::Battle; }, 4000, "battle starts");
  d.tap(233, 35);
  d.until([&] { return d.screen().page == Page::Pause; }, 4000, "battle pauses");
  d.select(1);
  d.until([&] { return d.screen().page == Page::Result; }, 4000, "retreat reaches result");
  acknowledge(d);
}
void checkLimitBanner(Driver& d, const char* text, const char* shot) {
  d.shot("daily-limit-home");
  d.homeMenu(); d.frames();
  d.check(d.screen().page == Page::Menu && d.screen().selected == unsigned(MenuItem::Region) &&
          rendered_text::contains(text, theme::kGold, 78, 130),
          "daily limit banner replaces the misleading countdown");
  d.shot(shot);
  progression_support::toHome(d, "daily limit menu");
}
}
void scenarioEncounterQueue(Driver& d, const std::string& phase) {
  d.frames();
  if (phase == "run") {
    bootNewSave(d);
    d.check(d.save().phase == Phase::Walking && d.save().today.encounters == 0 &&
            d.save().encounterQueueSize == 0, "new save starts walking with an empty daily count");
    const uint16_t firstTarget = d.save().encounterTarget;
    d.walkToEncounter();
    d.check(d.save().phase == Phase::EncounterReady && pendingEncounterCount(d.save()) == 1 &&
            d.save().encounterQueueSize == 0 && d.save().today.encounters == 1 &&
            d.save().explorationCredit == 0 && d.save().explorationSpent == firstTarget &&
            d.save().totalSteps == firstTarget,
            "first encounter consumes its target, resets credit and does not queue");
    const uint64_t totalAtTrigger = d.save().totalSteps;
    const uint64_t walkedAtTrigger = d.save().progress[0].walked;
    d.walk(20);
    d.check(d.save().phase == Phase::EncounterReady && d.save().explorationCredit == 0 &&
            d.save().totalSteps == totalAtTrigger + 20 &&
            d.save().progress[0].walked == walkedAtTrigger + 20,
            "active encounter pauses exploration credit but keeps total and partner progress");
    d.shot("active-encounter-home");
    d.homeMenu(); d.frames();
    d.check(rendered_text::contains("继续遭遇1", theme::kGold, 78, 130), "menu resumes the single active encounter");
    progression_support::toHome(d, "active encounter menu");
    resolveEncounter(d);
    d.check(d.save().phase == Phase::Walking && d.save().encounter.id == 0 &&
            d.save().today.encounters == 1 && d.save().explorationCredit == 0,
            "finishing the encounter returns to walking with zero credit");
    d.walkToEncounter();
    d.check(d.save().phase == Phase::EncounterReady && d.save().today.encounters == 2 &&
            d.save().encounterQueueSize == 0 && d.save().explorationCredit == 0,
            "second encounter of the day triggers without queueing");
    resolveEncounter(d);
    const uint64_t totalBeforeLimit = d.save().totalSteps;
    d.walk(20);
    d.check(d.save().phase == Phase::Walking && d.save().today.encounters == 2 &&
            d.save().explorationCredit == 0 && d.save().totalSteps == totalBeforeLimit + 20,
            "daily limit pauses exploration while total and partner progress continue");
    checkLimitBanner(d, "今日遭遇已达上限 (2/2)", "daily-limit-menu");
    d.state("queue-end"); d.close();
  } else if (phase == "reload") {
    d.frames();
    d.state("queue-restored");
    d.check(d.screen().page == Page::Home && d.save().schema == kSchemaVersion &&
            d.save().phase == Phase::Walking && d.save().encounterQueueSize == 0 &&
            d.save().today.encounters == 2 && d.save().explorationCredit == 0,
            "restart keeps the daily count, empty queue and paused exploration");
    checkLimitBanner(d, "今日遭遇已达上限 (2/2)", "daily-limit-reloaded");
    d.homeMenu(); d.select(MenuItem::Settings); d.select(0);
    d.check(d.screen().page == Page::Clock, "clock page opens for next-day setup");
    d.select(1); d.press(SDL_SCANCODE_RIGHT); d.press(SDL_SCANCODE_RETURN);
    d.select(2); d.press(SDL_SCANCODE_RIGHT); d.press(SDL_SCANCODE_RETURN);
    d.select(7); d.advance(1200);
    d.check(d.save().clock.trusted && d.save().today.dayKey == 20261101 &&
            d.save().today.encounters == 0 && d.save().historySize >= 1 &&
            d.save().history[d.save().historySize - 1].encounters == 2,
            "next day resets the daily encounter count and archives the previous day");
    progression_support::toHome(d, "next day");
    d.walkToEncounter();
    d.check(d.save().phase == Phase::EncounterReady && d.save().today.encounters == 1 &&
            d.save().encounterQueueSize == 0 && d.save().explorationCredit == 0,
            "next day walking triggers a fresh encounter from zero credit");
    d.state("queue-end"); d.close();
  } else if (phase == "schema8") {
    d.frames();
    d.check(d.save().schema == kSchemaVersion && d.save().encounter.id == 1 &&
            d.save().encounter.species == 72 && d.save().encounter.seed == 0x2468ace0u &&
            d.save().totalSteps == 300 && d.save().explorationCredit == 0 &&
            d.save().encounterQueueSize == 0 && d.save().today.encounters == 0,
            "schema8 single encounter migrates without changing its snapshot or step balance");
    if (d.screen().page == Page::DateWelcome) { d.select(0); d.select(7); d.frames(); }
    d.check(d.screen().page == Page::Home && pendingEncounterCount(d.save()) == 1,
            "migrated single encounter opens home with its badge");
    d.shot("schema8-migrated");
    d.state("queue-end"); d.close();
  } else if (phase == "schema8-reload") {
    d.frames();
    d.state("queue-restored");
    d.check(d.screen().page == Page::Home && d.save().encounter.id == 1 &&
            d.save().encounter.species == 72 && d.save().encounterQueueSize == 0,
            "migrated single encounter survives restart");
    d.state("queue-end"); d.close();
  } else d.check(false, "unknown encounter scenario phase");
}
} }
