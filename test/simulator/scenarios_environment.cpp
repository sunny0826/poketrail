#include "driver.hpp"

namespace simulator { namespace e2e {
namespace {
void start(Driver& d) {
  if (d.screen().page == Page::DateWelcome) { d.select(0); d.select(7); }
  d.check(d.save().starter == 1, "starter available");
}
void clockPage(Driver& d) {
  d.homeMenu(); d.select(MenuItem::Settings); d.select(0);
  d.check(d.screen().page == Page::Clock, "clock settings visible");
}
}
void scenarioClock(Driver& d, const std::string& phase) {
  if (phase == "reload") {
    d.advance(1200);
    d.check(d.save().clock.calibrated && d.save().clock.trusted, "clock trusted after process restart");
    d.check(!d.save().clock.pending.active, "clock transaction completed");
    d.state("reloaded"); d.shot("clock-reloaded"); d.close(); return;
  }
  if (phase == "captured") {
    d.frames();
    d.check(d.save().clock.calibrated && d.save().clock.trusted, "capture run keeps a known clock");
    const uint16_t species = d.save().recentSize ? d.save().recent[d.save().recentSize - 1].species : 0;
    d.check(species != 0 && d.save().captureCounts[species - 1] == 1 &&
            d.save().firstCapture[species - 1].at.timeKnown &&
            d.save().firstCapture[species - 1].at.dayKey == 20261031,
            "known-date capture records its real date");
    d.walk(10);
    d.check(d.save().today.steps > 0 && d.save().undatedSteps == 0, "post-capture walking stays dated");
    d.state("clock-captured"); d.shot("clock-captured"); d.close(); d.state("closed"); return;
  }
  if (phase == "midnight") {
    d.frames();
    d.check(d.screen().page == Page::DateWelcome && !d.save().clock.calibrated,
            "uncalibrated midnight fixture starts on the date gate");
    d.select(0); d.select(7);
    d.until([&] { return d.screen().page == Page::Home && d.save().clock.trusted; }, 2000,
            "date setup reaches home");
    const auto day = d.save().today.dayKey; const auto total = d.save().totalSteps;
    d.walk(140);
    d.check(d.save().today.dayKey > day, "walking crosses midnight");
    d.check(d.save().totalSteps >= total + 140, "midnight preserves cumulative walking");
    d.check(d.save().historySize > 0, "midnight archives previous day");
    clockPage(d); d.select(2); d.press(SDL_SCANCODE_LEFT); d.press(SDL_SCANCODE_RETURN);
    const Save before = d.save(); const int64_t utcBefore = d.rtcUtc();
    d.select(7); d.advance(1200);
    d.check(d.save().clock.trusted && d.save().clock.calibrationEpoch == before.clock.calibrationEpoch + 1,
            "explicit backward clock starts one new epoch");
    d.check(d.rtcUtc() < utcBefore - 86330 && d.rtcUtc() > utcBefore - 86470, "UI moved RTC back one day");
    d.check(d.save().today.dayKey == day && d.save().today.steps == 0 &&
            d.save().today.epoch == d.save().clock.calibrationEpoch,
            "backward calibration starts empty selected day");
    d.check(d.save().totalSteps == before.totalSteps && d.save().explorationCredit == before.explorationCredit &&
            d.save().undatedSteps == before.undatedSteps, "backward calibration preserves walking accounts");
    d.check(d.save().historySize == before.historySize + 1 &&
            d.save().history[d.save().historySize - 1].steps == before.today.steps,
            "backward calibration archives prior day");
    d.state("clock-final"); d.shot("clock-final"); d.close(); d.state("closed"); return;
  }
  d.frames();
  d.check(d.screen().page == Page::DateWelcome && !d.save().clock.trusted && d.save().totalSteps == 0,
          "blank save blocks gameplay behind the date gate");
  d.press(SDL_SCANCODE_W); d.press(SDL_SCANCODE_TAB); d.advance(3000);
  d.check(d.screen().page == Page::DateWelcome && d.save().totalSteps == 0 && d.save().undatedSteps == 0,
          "unknown time submits no step events");
  d.press(SDL_SCANCODE_W); d.press(SDL_SCANCODE_TAB); d.advance(200);
  d.select(0); d.check(d.screen().page == Page::Clock, "date gate opens the clock page directly");
  d.select(7);
  d.until([&] { return d.screen().page == Page::Starter; }, 4000, "setting time reaches starter");
  d.select(0);
  d.until([&] { return d.screen().page == Page::Home; }, 4000, "starter reaches home");
  d.check(d.save().clock.calibrated && d.save().clock.trusted && d.save().today.dayKey == 20261031,
          "quick date setup unlocks the device on a known day");
  d.walk(10);
  d.check(d.save().today.steps > 0 && d.save().undatedSteps == 0, "dated walking records today's steps");
  const auto dated = d.save().today.steps; const auto epoch = d.save().clock.calibrationEpoch;
  d.fault(Fault::ClockInvalid); d.advance(1200);
  d.check(d.screen().page == Page::DateWelcome && !d.save().clock.trusted,
          "RTC failure returns to the date gate");
  const auto total = d.save().totalSteps;
  d.press(SDL_SCANCODE_W); d.press(SDL_SCANCODE_TAB); d.advance(3000);
  d.check(d.save().totalSteps == total && d.save().undatedSteps == 0,
          "walking during unknown time is not submitted");
  d.press(SDL_SCANCODE_W); d.press(SDL_SCANCODE_TAB); d.advance(200);
  d.select(0);
  const auto& draft = d.screen();
  const auto anchor = d.save().clock.anchor; pokedex::calendar::CivilTime reference;
  d.check(draft.clockNeedsSync && pokedex::calendar::fromUtc(anchor.utcSeconds, anchor.offsetMinutes, reference) &&
          draft.civil.year == reference.year && draft.civil.month == reference.month &&
          draft.civil.day == reference.day && draft.civil.hour == reference.hour &&
          draft.civil.minute == reference.minute,
          "invalid RTC shows a marked draft from the last trusted date");
  d.check(!d.save().clock.pending.active && d.save().clock.calibrationEpoch == epoch,
          "opening the clock draft does not silently recalibrate");
  d.shot("clock-invalid-draft");
  d.fault(Fault::None); d.select(7);
  d.until([&] { return d.screen().page == Page::Home && d.save().clock.trusted; }, 2000,
          "manual resync recovers RTC");
  d.check(d.save().totalSteps == total && d.save().undatedSteps == 0 && d.save().today.steps == dated,
          "recovery does not backfill blocked walking");
  d.walk(5);
  d.check(d.save().today.steps > dated && d.save().undatedSteps == 0, "dated walking resumes after recovery");
  d.state("clock-final"); d.shot("clock-final"); d.close(); d.state("closed");
}
void scenarioLifecycle(Driver& d, const std::string& phase) {
  start(d);
  if (phase == "sleep") {
    d.advance(31000); d.check(d.dimmed(), "idle display sleeps");
    d.tap(233, 238); d.check(d.dimmed(), "touch cannot wake"); d.wake();
    d.check(!d.dimmed(), "power wakes");
    const auto page = d.screen().page;
    const auto boot = d.save().bootGeneration;
    d.press(SDL_SCANCODE_P); d.check(d.dimmed(), "short power press sleeps the display");
    d.press(SDL_SCANCODE_P);
    d.check(!d.dimmed() && d.screen().page == page && d.save().bootGeneration == boot,
            "next short power press resumes the same page without a new boot");
    const auto beforeWalk = d.save().totalSteps;
    d.press(SDL_SCANCODE_W); d.press(SDL_SCANCODE_TAB);
    d.focusLost(true);
    d.advance(6000);
    d.check(d.save().totalSteps >= beforeWalk + 8, "host focus changes do not interrupt scripted walking");
    d.focusLost(); d.advance(2000);
    const auto stopped = d.save().totalSteps;
    d.advance(3000);
    d.check(d.save().totalSteps == stopped, "scripted focus loss stops walking");
    d.key(SDL_SCANCODE_RIGHT, true); d.focusLost();
    d.homeMenu(); d.select(MenuItem::Explore); d.shot("awake-after-focus"); d.close();
  } else if (phase == "close-save" || phase == "close-clock") {
    d.walk(10);
    d.fault(phase == "close-clock" ? Fault::ClockWrite : Fault::BeforeWrite);
    d.close(Driver::Close::Protected); d.check(d.faultHits() > 0, "close save fault was exercised");
    d.frames(); d.shot("protected-close"); d.fault(Fault::None); d.close();
  } else if (phase == "throw-focus" || phase == "throw-close") {
    d.check(d.screen().page == Page::Throw, "throw fixture ready");
    d.key(SDL_SCANCODE_RIGHT, true);
    d.check(d.screen().charging, "throw held");
    d.advance(600);
    if (phase == "throw-focus") {
      d.focusLost(); d.check(!d.runtime().engine().throwView().active, "focus loss releases and settles held throw");
      d.check(d.save().encounter.usedBalls == 1, "focus loss uses one throw"); d.finishCapture(); d.close();
    } else { d.close(); d.check(d.save().encounter.usedBalls == 1, "close settles one held throw"); }
  } else d.check(false, "unknown lifecycle phase");
  d.state("closed");
}
} }
