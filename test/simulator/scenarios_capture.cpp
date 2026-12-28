#include "driver.hpp"
#include "viewer_screen.hpp"
#include "capture_badge_checks.hpp"
#include "../support/rendered_text.hpp"

namespace simulator {
namespace e2e {
namespace {

constexpr uint16_t kThrowSpecies = 72;
}

void waitSettled(Driver& d, const char* what) {
  d.until(
      [&] {
        const Page p = d.screen().page;
        return p == Page::Result || p == Page::Error || p == Page::Throw;
      },
      20000, what);
}

namespace {
unsigned captureSpeciesTotal(const Save& s) {
  unsigned total = 0;
  for (uint16_t id = 1; id <= kSpeciesCount; ++id)
    if (s.captureCounts[id - 1]) ++total;
  return total;
}

uint16_t capturedSpecies(const Save& s) {
  for (uint16_t id = 1; id <= kSpeciesCount; ++id)
    if (s.captureCounts[id - 1]) return id;
  return 0;
}
}

void bootNewSave(Driver& d) {
  d.frames();
  d.check(d.screen().page == Page::DateWelcome, "new save opens date welcome");
  d.shot("date-welcome");
  d.select(0);
  d.until([&] { return d.screen().page == Page::Clock; }, 4000, "welcome opens the clock editor");
  d.select(7);
  d.until([&] { return d.screen().page == Page::Starter; }, 4000, "starter page after setting date");
  d.shot("starter");
  d.select(0);
  d.until([&] { return d.screen().page == Page::Home; }, 4000, "home after choosing starter");
  d.check(d.save().starter == 1, "starter 1 selected");
  d.check(d.save().clock.calibrated && d.save().clock.trusted, "new save has a trusted date");
}

void enterAndWinBattle(Driver& d, bool fixed) {
  d.homeMenu();
  d.select(MenuItem::Encounter);
  d.until([&] { return d.screen().page == Page::Encounter; }, 4000, "menu opens the encounter");
  d.select(0);
  d.until([&] { return d.screen().page == Page::Battle; }, 4000, "battle starts");
  d.shot("battle-start");
  if (fixed) d.replayBattle(); else d.winBattle();
  d.until([&] { return d.save().phase == Phase::ThrowReady; }, 30000, "throw ready after winning");
  d.shot("throw-ready");
}

void acknowledge(Driver& d) {
  const auto completed = d.save().encounter.id;
  if (d.save().encounterQueueSize > 0) d.back(); else d.press(SDL_SCANCODE_RETURN);
  d.until([&] { return d.screen().page == Page::Home; }, 4000, "result acknowledged to home");
  d.check(d.save().encounter.id != completed && d.save().encounter.id == 0 &&
          d.save().phase == Phase::Walking && d.save().result == Result::None,
          "acknowledge closes the encounter and returns to walking");
}

namespace {
void checkCaptureRecord(Driver& d, uint16_t species) {
  const Save& s = d.save();
  d.check(s.captureCounts[species - 1] == 1, "exactly one capture of the species");
  d.check(owns(s, species), "species marked owned");
  d.check(s.recentSize >= 1 && s.recent[s.recentSize - 1].species == species,
          "capture appended to recent records");
  d.check(s.firstCapture[species - 1].at.timeKnown && s.firstCapture[species - 1].at.dayKey == 20261031,
          "first capture records the known date");
}

}

void scenarioCapture(Driver& d, const std::string& phase) {
  const bool english = phase == "english" || phase == "english-reload";
  if (phase == "run" || phase == "fixed" || phase == "slow" || phase == "english") {
    if (english) {
      d.select(1); d.select(1); d.select(2);
      d.check(d.runtime().language() == pokedex::i18n::Language::English, "capture journey selects English through welcome");
      d.check(d.screen().selected == 1, "language returns to the same welcome entry");
    }
    if (phase != "fixed") {
      bootNewSave(d);
      checkCaptureBadge(d, 0, "gifted-starter");
      d.walkToEncounter();
      d.check(d.save().phase == Phase::EncounterReady, "encounter ready after walk");
    } else {
      d.frames();
      d.check(d.screen().page == Page::Home && d.save().phase == Phase::EncounterReady,
              "fixed capture fixture starts on home with an encounter");
      checkCaptureBadge(d, 0, "gifted-starter");
    }
    const uint16_t species = d.save().encounter.species;
    d.event("capture-encounter", "species=" + std::to_string(species) +
                                     " seed=" + std::to_string(d.save().encounter.seed));
    enterAndWinBattle(d, phase == "fixed");
    if (phase == "slow") d.fault(Fault::SlowWrite);
    d.throwBall(true);
    if (phase == "slow") {
      d.fault(Fault::None);
      d.check(d.faultHits() > 0, "slow storage injection was exercised");
    }
    d.check(d.screen().capture.active && d.screen().page == Page::Throw,
            "committed throw starts its animation before the result page");
    d.check(captureFrameAt(d.screen().capture, d.now()).stage == CaptureStage::Flight &&
            capture_badge_test::iconAt(kBallX, kHandY),
            "first rendered frame after commit shows the ball at the start of flight");
    d.shot("capture-flight-start");
    d.advance(240);
    d.check(captureFrameAt(d.screen().capture, d.now()).stage == CaptureStage::Flight,
            "flight remains visible after commit regardless of save duration");
    d.shot("capture-flight-middle");
    d.finishCapture();
    waitSettled(d, "commit settles after the throw");
    d.check(d.screen().page == Page::Result, "result page shown only after commit");
    d.check(d.save().result == Result::Captured, "capture result published");
    checkCaptureRecord(d, species);
    d.shot("result-captured");
    if (english) {
      const char* name = pokedex::i18n::speciesName(pokedex::i18n::Language::English, species);
      const char* types = pokedex::i18n::speciesTypes(pokedex::i18n::Language::English, species);
      d.check(rendered_text::contains("Caught!", theme::kText) &&
              rendered_text::contains(name, theme::kGold), "capture result displays English outcome and species");
      (void)types;
    }
    acknowledge(d);
    checkCaptureBadge(d, 1, "first-capture");
    d.homeMenu();
    d.select(MenuItem::Pokedex);
    d.until([&] { return d.screen().page == Page::Viewer; }, 4000, "viewer opens after capture");
    d.frames();
    for (unsigned i = 0; pokedex::viewer_screen::species() != species && i < kSpeciesCount; ++i)
      d.press(SDL_SCANCODE_RIGHT);
    d.check(pokedex::viewer_screen::species() == species, "viewer displays captured species");
    d.shot("viewer-after-capture");
    if (english) {
      const char* name = pokedex::i18n::speciesName(pokedex::i18n::Language::English, species);
      const char* types = pokedex::i18n::speciesTypes(pokedex::i18n::Language::English, species);
      d.check(rendered_text::contains(name, theme::kText) &&
              rendered_text::contains(types, theme::kBlue), "captured viewer renders English name and type");
    }
    d.back();
    d.until([&] { return d.screen().page == Page::Menu; }, 4000, "back to menu from viewer");
    d.check(d.screen().selected == unsigned(MenuItem::Pokedex), "viewer back keeps the Pokédex tile focused");
    d.select(MenuItem::Partner);
    d.until([&] { return d.screen().page == Page::CarriedPartner; }, 4000, "carried partner opens");
    d.select(0);
    d.until([&] { return d.screen().page == Page::Partners; }, 4000, "partners list opens");
    d.select(1);
    d.until([&] { return d.screen().page == Page::PartnerDetail; }, 4000, "partner detail opens");
    d.check(d.screen().species == species, "partner detail shows captured species");
    d.shot("partner-detail");
    d.back();
    d.until([&] { return d.screen().page == Page::Partners; }, 4000, "back to partners");
    d.back();
    d.until([&] { return d.screen().page == Page::CarriedPartner; }, 4000, "back to carried partner");
    d.back();
    d.until([&] { return d.screen().page == Page::Menu; }, 4000, "back to menu");
    d.select(MenuItem::Records);
    d.until([&] { return d.screen().page == Page::Records; }, 4000, "records opens");
    d.select(0);
    d.until([&] { return d.screen().page == Page::FirstCaptures; }, 4000, "first captures opens");
    d.frames();
    for (unsigned i = 0; d.screen().selected != species - 1 && i <= kSpeciesCount; ++i)
      d.press(SDL_SCANCODE_RIGHT);
    d.check(d.screen().selected == species - 1 && d.save().firstCapture[d.screen().selected].species == species,
            "first capture card displays actual capture");
    d.shot("first-captures");
    if (english) {
      char card[64];
      snprintf(card, sizeof(card), "#%03u %s", unsigned(species),
               pokedex::i18n::speciesName(pokedex::i18n::Language::English, species));
      d.check(rendered_text::contains(card, theme::kGold), "first-capture card renders the English record");
    }
    d.back();
    d.until([&] { return d.screen().page == Page::Records; }, 4000, "back to records");
    d.check(d.screen().selected == 0, "first captures back restores its records tile");
    d.back();
    d.until([&] { return d.screen().page == Page::Menu; }, 4000, "back to menu");
    d.check(d.screen().selected == unsigned(MenuItem::Records), "records back focuses the records tile");
    d.back();
    d.until([&] { return d.screen().page == Page::Home; }, 4000, "back home from menu");
    d.event("capture-run-done", "species=" + std::to_string(species));
    d.close();
  } else if (phase == "reload" || phase == "english-reload") {
    if (english) d.check(d.runtime().language() == pokedex::i18n::Language::English,
                         "capture journey restores English in a new process");
    d.frames();
    d.check(d.screen().page == Page::Home, "reload lands on home");
    d.check(d.save().starter == 1, "starter survives restart");
    d.check(d.save().totalSteps >= 500, "steps survive restart");
    d.check(captureSpeciesTotal(d.save()) == 1, "exactly one capture after restart");
    checkCaptureRecord(d, capturedSpecies(d.save()));
    d.check(d.save().phase == Phase::Walking && d.save().encounter.id == 0 &&
            d.save().today.encounters == 1 && d.save().explorationCredit == 0,
            "capture leaves walking with zero credit and one daily encounter");
    checkCaptureBadge(d, 1, "capture-reloaded");
    d.shot("capture-reload");
    d.close();
  }
}

void scenarioThrows(Driver& d, const std::string& phase) {
  if (phase == "run") {
    d.frames();
    d.check(d.screen().page == Page::Throw, "throw fixture opens throw page");
    d.check(d.save().phase == Phase::ThrowReady, "fixture starts throw ready");
    d.check(d.save().encounter.species == kThrowSpecies, "fixture species 72");
    d.check(d.save().encounter.usedBalls == 0, "fixture has no attempts");
    d.check(d.save().encounter.ruleVersion == 3, "fixture uses rule 3");
    const uint64_t ballsSpent0 = d.save().ballsSpent;
    const uint64_t encounterId = d.save().encounter.id;
    d.throwBall(false);
    d.finishCapture();
    waitSettled(d, "first throw settles");
    d.check(d.screen().page == Page::Throw, "first miss returns to throw page");
    d.check(d.save().encounter.usedBalls == 1, "first attempt recorded");
    d.check(d.save().encounter.attempts[0].used && d.save().encounter.attempts[0].timing == Timing::Miss,
            "first attempt missed");
    d.shot("throw-first-miss");
    d.throwBall(false);
    d.finishCapture();
    waitSettled(d, "second throw settles");
    d.check(d.screen().page == Page::Result, "second miss resolves the encounter");
    d.check(d.save().result == Result::Escaped, "encounter escaped");
    d.check(d.save().phase == Phase::Resolved, "encounter resolved");
    d.check(d.save().encounter.usedBalls == 2, "exactly two attempts");
    d.check(!owns(d.save(), kThrowSpecies) && !d.save().captureCounts[kThrowSpecies - 1],
            "no capture recorded");
    d.check(d.save().ballsSpent == ballsSpent0, "rule 3 leaves ball stock untouched");
    d.shot("throw-escaped");
    acknowledge(d);
    d.check(captureSpeciesTotal(d.save()) == 0, "records unchanged after escape");
    d.walkToEncounter();
    d.check(d.save().phase == Phase::EncounterReady && d.save().encounter.id != encounterId, "next encounter uses a new id");
    d.check(d.save().encounter.usedBalls == 0, "next encounter is fresh");
    d.shot("next-encounter");
    d.event("throws-run-done", "old=" + std::to_string(encounterId) +
                                   " new=" + std::to_string(d.save().encounter.id));
    d.close();
  } else if (phase == "reload") {
    d.frames();
    d.check(d.save().phase == Phase::EncounterReady, "new encounter survives restart");
    d.check(d.save().encounter.usedBalls == 0, "new encounter has no attempts");
    d.shot("throws-reload");
    d.close();
  } else if (phase == "aim") {
    aimBeforeThrow(d);
    d.event("throws-aim-done", "id=" + std::to_string(d.save().encounter.id));
    d.close();
  } else if (phase == "aim-reload") {
    d.frames();
    d.until([&] { return d.screen().page == Page::Throw; }, 4000, "the throw page reopens");
    d.check(d.save().phase == Phase::ThrowReady, "the pending throw survives restart");
    d.check(d.save().encounter.usedBalls == 1, "the spent attempt is still recorded");
    d.check(!d.runtime().engine().throwView().active,
            "restart restores the aiming state, not the RAM throw window");
    d.advance(3000);
    d.check(d.save().encounter.usedBalls == 1,
            "waiting after restart spends no further attempt");
    d.shot("aim-reload");
    d.close();
  }
}

void scenarioRetry(Driver& d, const std::string& phase) {
  if (phase == "before" || phase == "after" || phase == "readback") {
    d.frames();
    d.check(d.screen().page == Page::Throw, "throw fixture opens throw page");
    d.check(d.save().encounter.species == kThrowSpecies, "fixture species 72");
    d.event("retry-seed", "seed=" + std::to_string(d.save().encounter.seed) +
                              " rule=" + std::to_string(d.save().encounter.ruleVersion));
    d.fault(phase == "before" ? Fault::BeforeWrite : phase == "after" ? Fault::AfterWrite : Fault::ReadBack);
    d.throwBall(true);
    d.check(!d.screen().capture.active, "failed commit starts no reward animation");
    d.check(d.screen().page == Page::Error, "error page replaces result before commit");
    d.check(!owns(d.save(), kThrowSpecies), "no reward before commit");
    d.check(d.save().captureCounts[kThrowSpecies - 1] == 0, "no capture count before commit");
    d.check(d.save().result == Result::Won && d.save().encounter.usedBalls == 0, "failed save preserves pre-throw published state");
    d.check(d.faultHits() > 0, "capture save fault was exercised");
    d.shot("retry-error");
    d.fault(Fault::None);
    d.key(SDL_SCANCODE_RETURN, true);
    d.frames(20);
    d.check(d.screen().page == Page::Result, "held retry confirms once and cannot acknowledge the result");
    d.key(SDL_SCANCODE_RETURN, false);
    d.frames(4);
    d.until([&] { return d.screen().page == Page::Result; }, 20000, "retry commits the same candidate");
    d.check(d.save().result == Result::Captured, "retry preserves the capture outcome");
    d.check(d.save().captureCounts[kThrowSpecies - 1] == 1, "exactly one reward after retry");
    const ThrowAttempt& a = d.save().encounter.attempts[0];
    d.check(a.used && a.timing == Timing::Perfect && a.captured, "retry preserves the successful perfect throw");
    d.event("retry-attempt", "roll=" + std::to_string(a.roll) +
                                 " probability=" + std::to_string(a.probability));
    d.shot("retry-success");
    acknowledge(d);
    d.close();
  } else if (phase == "reload") {
    d.frames();
    d.check(d.screen().page == Page::Home, "reload lands on home");
    d.check(d.save().phase == Phase::Walking && pendingEncounterCount(d.save()) == 0 &&
            d.save().explorationCredit == 500, "confirmation and restart retain unspent credit without refilling");
    d.walk(1);
    d.check(d.save().phase == Phase::EncounterReady && d.save().encounter.id == 2,
            "new walking spends retained credit on the next encounter");
    d.check(d.save().captureCounts[kThrowSpecies - 1] == 1, "capture persists once");
    d.check(owns(d.save(), kThrowSpecies), "ownership persists");
    d.check(d.save().recentSize >= 1 && d.save().recent[d.save().recentSize - 1].species == kThrowSpecies,
            "capture record persists after restart");
    d.shot("retry-reload");
    d.close();
  }
}

}
}
