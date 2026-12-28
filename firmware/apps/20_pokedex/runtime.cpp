#include "runtime.hpp"
#include "viewer_screen.hpp"
#include "battle_presentation.hpp"
#include <algorithm>
namespace pokedex { namespace ui {
using namespace adventure;
namespace {
constexpr uint32_t kStepActiveMs = 2000;
constexpr uint32_t kInputActiveDeferMs = 3000;
constexpr uint32_t kCheckpointDeferralMs = 120000;
}
CommitStatus TimedStore::commit(const Save& s) {
  platform_.stopVibration();
  uint32_t start = platform_.now();
  auto result = store_.commit(s);
  metrics_.maxCommitMs = std::max(metrics_.maxCommitMs, platform_.now() - start);
  ++metrics_.commits; return result;
}
Runtime::Runtime(Store& store, Platform& platform, TestModeHost* testHost)
    : platform_(platform), testHost_(testHost), store_(store, platform, metrics_), engine_(store_) {}
bool Runtime::startStartup() {
  graphicsReady_ = screens_.begin();
  startupActive_ = graphicsReady_ && screens_.startup(0);
  startupStarted_ = startupRendered_ = platform_.now();
  if (!startupActive_) {
    drawGraphicsError(screen_.battery, language());
    ++metrics_.displayErrors;
  }
  return startupActive_;
}
bool Runtime::begin(bool persistBoot) {
  graphicsReady_ = screens_.begin();
  viewer_screen::setFeedback([](uint16_t d, void* context) { static_cast<Runtime*>(context)->feedback(d); }, this);
  engine_.begin(persistBoot);
  uint32_t now = platform_.now();
  if (!persistBoot && engine_.ready()) {
    const auto reading = makeReading(platform_.readClock(), now,
                                     engine_.view().clock.offsetMinutes, false);
    if (reading.trusted) engine_.adoptClock(reading);
  }
  syncTestMode();
  lastActivity_ = lastSamplePoll_ = lastInput_ = lastCheckpoint_ = now;
  pollBattery(now, true);
  batchId_ = engine_.view().lastStepBatch;
  notifiedEncounter_ = engine_.view().nextEncounterId - 1;
  if (engine_.ready()) pollClock(now);
  syncPage();
  return graphicsReady_;
}
bool Runtime::injectSteps(unsigned count) {
  if (!testHost_ || !testHost_->testMode() || !engine_.ready() || engine_.savePending()) return false;
  if (count > UINT32_MAX - testStepsRemaining_) return false;
  testStepsRemaining_ += count;
  fillTestSteps();
  return true;
}
void Runtime::openTestPage(Page page, bool failure) {
  navigate(page);
  if (page == Page::TestEntry && screen_.testMode) testEntryReturn_ = Page::TestHub;
  screen_.testFailure = failure;
  dirty_ = true;
}
void Runtime::fillTestSteps() {
  if (!testStepsRemaining_ || engine_.savePending()) return;
  if (!testHost_ || !testHost_->testMode() || !engine_.ready()) {
    testStepsRemaining_ = 0;
    return;
  }
  const unsigned capacity = unsigned(adventure::Engine::kStepQueueCapacity);
  const unsigned queued = unsigned(engine_.bufferedSteps());
  if (queued >= capacity) return;
  const unsigned room = capacity - queued;
  const uint32_t now = platform_.now();
  while (testStepsRemaining_ && pendingStepCount_ < capacity && pendingStepCount_ < room) {
    StepEvent event;
    event.batchId = ++batchId_;
    event.clock = readingAt(now);
    event.partner = engine_.view().partner;
    pendingSteps_[pendingStepCount_++] = event;
    --testStepsRemaining_;
  }
}
void Runtime::syncTestMode() {
  if (!testHost_) return;
  const bool wasTest = screen_.testMode;
  screen_.testMode = testHost_->testMode();
  if (screen_.testMode) {
    const auto& clock = engine_.view().clock;
    if (clock.calibrated && !clock.pending.active && clock.anchor.utcSeconds)
      testHost_->mode().beginSimulation(platform_.now(), clock.anchor.utcSeconds, clock.offsetMinutes);
  }
  if (screen_.testMode == wasTest) return;
  screens_.invalidate();
  dirty_ = true;
}

void Runtime::waitForRelease() {
  menuButtons_.reset(); releaseGate_ = true;
}
void Runtime::navigate(Page page) {
  screen_.page = page; screen_.selected = 0; screen_.editing = false;
  screen_.testFailure = false;
  screen_.battleEffectOverride = false;
  screen_.battleEffectStartMs = 0;
  screen_.throwCommitting = false;
  battleEffectChecked_ = false;
  screens_.invalidate(); dirty_ = true; waitForRelease();
  screen_.command = CommandResult::Applied;
  if (page == Page::Viewer) {
    viewer_screen::setCollectionLabel(&Runtime::collectionLabel, this);
    viewer_screen::setEvolutionPreview(&Runtime::hasEvolutionPreview, this);
    viewer_screen::invalidate(); viewer_screen::begin();
  }
}
void Runtime::openMenu(MenuItem focus) {
  navigate(Page::Menu);
  unsigned index = unsigned(focus);
  for (unsigned i = 0; i < kMenuItemCount && !menuSelectable(screen_, engine_, index); ++i)
    index = (index + 1) % kMenuItemCount;
  screen_.selected = index;
}
bool Runtime::battleFinishing() const {
  if (screen_.page != Page::Battle || engine_.battleView().active || engine_.savePending())
    return false;
  const uint32_t now = platform_.now();
  return battleEffectActive(engine_.battleView(), now) ||
         (screen_.battleEffectOverride &&
          now - screen_.battleEffectStartMs < kBattleEffectMs);
}
bool Runtime::safe() const {
  const PracticeStage stage = practiceCapture_.stage();
  const bool practiceBusy = (stage == PracticeStage::Battle && !practiceCapture_.battleView().paused) ||
                            stage == PracticeStage::Throwing;
  return !(engine_.battleView().active && !engine_.battleView().paused) && !battleFinishing() &&
         !engine_.throwView().active && !practiceBusy &&
         screen_.page != Page::Evolution && screen_.page != Page::EvolutionPreview;
}
void Runtime::syncPage() {
  syncLanguage();
  if (screen_.testMode && testHost_ &&
      (screen_.page == Page::TestHub || screen_.page == Page::TestFaults ||
       screen_.page == Page::TestDiagnostics)) {
    screen_.testFault = testHost_->fault();
    screen_.testDiagnostics = testHost_->diagnostics();
  }
  const auto& v = engine_.view();
  if (engine_.ready() && !engine_.savePending() && v.phase == Phase::EncounterReady && v.nextEncounterId - 1 != notifiedEncounter_) {
    notifiedEncounter_ = v.nextEncounterId - 1; feedback(Haptic::Encounter);
  }
  if (isTestPage(screen_.page)) return;
  if (screen_.page == Page::Language) {
    if (engine_.savePending() && languageReturn_ != Page::Error) navigate(Page::Error);
    return;
  }
  if (engine_.ready() && !engine_.savePending() && !clockKnown(v)) {
    if (screen_.page != Page::Clock && screen_.page != Page::DateWelcome)
      navigate(Page::DateWelcome);
    return;
  }
  if (screen_.page == Page::Viewer || screen_.page == Page::EvolutionPreviewTargets ||
      screen_.page == Page::EvolutionPreview) return;
  if (screen_.page == Page::Throw && screen_.capture.active) return;
  if (engine_.savePending() || !engine_.ready()) { if (screen_.page != Page::Error) navigate(Page::Error); return; }
  if (screen_.page == Page::DateWelcome) {
    navigate(v.starter ? Page::Home : Page::Starter); return;
  }
  if (!v.starter && screen_.page != Page::Clock) {
    if (screen_.page != Page::Starter) navigate(Page::Starter); return;
  }
  if (screen_.page == Page::Practice || screen_.page == Page::PracticeThrow ||
      screen_.page == Page::PracticeResult || (screen_.page == Page::Pause && screen_.practice)) return;
  if (battleFinishing()) return;
  if (v.phase == Phase::ThrowReady) {
    if (screen_.page != Page::Throw) navigate(Page::Throw);
  } else if (v.phase == Phase::Resolved) {
    if (screen_.page != Page::Result) navigate(Page::Result);
  }
  else if (v.phase == Phase::Battle) {
    Page page = engine_.battleView().paused ? Page::Pause : Page::Battle;
    if (screen_.page != page) navigate(page);
  } else if (screen_.page == Page::Error || screen_.page == Page::Battle || screen_.page == Page::Throw || screen_.page == Page::Result) navigate(Page::Home);
}
void Runtime::feedback(uint16_t duration) {
  feedback(duration >= 40 ? Haptic::Strong
                          : duration >= 20 ? Haptic::Medium : Haptic::Light);
}
void Runtime::feedback(Haptic kind) {
  uint32_t totalMs = 0;
  switch (kind) {
    case Haptic::Light:
      totalMs = 35;
      platform_.feedbackStrength(35, 180);
      break;
    case Haptic::Medium:
      totalMs = 50;
      platform_.feedbackStrength(50, 215);
      break;
    case Haptic::Strong:
      totalMs = 80;
      platform_.feedbackStrength(80, 255);
      break;
    case Haptic::Encounter:
      totalMs = 200;
      platform_.feedbackDouble(65, 50, 85, 255);
      break;
  }
  detector_.suppressUntil(platform_.now() + totalMs + 200);
  wasVibrating_ = true;
}
void Runtime::battleFeedback() {
  const bool practice = screen_.page == Page::Practice;
  if (!practice && screen_.page != Page::Battle) return;
  const auto& b = practice ? practiceCapture_.battleView() : engine_.battleView();
  if (b.settlements > battleSettlements_ && platform_.now() - lastStepEventMs_ >= kStepActiveMs)
    feedback(b.special || b.lastTiming == Timing::Perfect
                 ? Haptic::Strong
                 : b.lastTiming == Timing::Miss ? Haptic::Light : Haptic::Medium);
  battleSettlements_ = b.settlements;
}
void Runtime::discardAnchors() {
  detector_.reset(); anchor_ = ClockReading(); clockDeferred_ = true;
}
void Runtime::sample(uint32_t now) {
  if (platform_.vibrationActive()) {
    detector_.suppressUntil(now + 200); wasVibrating_ = true;
  } else if (wasVibrating_) {
    detector_.suppressUntil(now + 200); wasVibrating_ = false;
  }
  if (hasSample_) metrics_.maxSampleGapMs = std::max(metrics_.maxSampleGapMs, now - lastSample_);
  if (hasSample_ && now - lastSample_ >= 100 && !gapReported_) {
    ++metrics_.qualityGaps; gapReported_ = true; discardAnchors();
  }
  if (now - lastSamplePoll_ < 20) return;
  lastSamplePoll_ = now;
  const Sample s = platform_.sample();
  if (s.ioError) ++metrics_.imuIoErrors;
  if (!s.fresh) { ++metrics_.noSample; return; }
  if (hasSample_) metrics_.maxSampleGapMs = std::max(metrics_.maxSampleGapMs, s.at - lastSample_);
  hasSample_ = true; lastSample_ = s.at; gapReported_ = false; ++metrics_.samples;
  const auto batch = detector_.sample(s.x, s.y, s.z, s.at, engine_.ready() ? engine_.view().partner : 0);
  if (batch.qualityGap) { ++metrics_.qualityGaps; discardAnchors(); }
  if (batch.count) lastStepEventMs_ = now;
  for (unsigned i = 0; i < batch.count; ++i) {
    if (!engine_.ready() || batchId_ == UINT64_MAX || !clockKnown(engine_.view())) continue;
    StepEvent event; event.batchId = ++batchId_; event.clock = readingAt(batch.events[i].monotonicMs);
    event.partner = batch.events[i].tag;
    pendingSteps_[pendingStepCount_++] = event;
    if (pendingStepCount_ >= adventure::Engine::kStepQueueCapacity && practiceCapture_.active()) endPractice();
  }
}
void Runtime::loop() {
  const uint32_t start = platform_.now();
  sample(start);
  Input input = platform_.pollInput();
  metrics_.maxInputGapMs = std::max(metrics_.maxInputGapMs, input.at - lastInput_); lastInput_ = input.at;
  if (input.any() || input.held) lastActivity_ = input.at;
  if (startupActive_) {
    const uint32_t elapsed = start - startupStarted_;
    if (elapsed < kStartupDurationMs) {
      if (start - startupRendered_ >= 40) {
        if (!screens_.startup(elapsed)) {
          startupActive_ = false;
          drawGraphicsError(screen_.battery, language());
          ++metrics_.displayErrors;
        }
        startupRendered_ = start;
        metrics_.maxRenderMs = std::max(metrics_.maxRenderMs, platform_.now() - start);
      }
      return;
    }
    startupActive_ = false;
    waitForRelease();
    input.power = false;
    lastActivity_ = start;
    dirty_ = true;
  }
  const bool testMode = screen_.testMode;
  if (!clockKnown(engine_.view()) && !testMode && !isTestPage(screen_.page)) pendingStepCount_ = 0;
  if (pendingStepCount_ && !(practiceCapture_.stage() == PracticeStage::Battle &&
                             !practiceCapture_.battleView().paused)) {
    engine_.observeSteps(pendingSteps_, pendingStepCount_, platform_.randomSeed());
    pendingStepCount_ = 0; dirty_ = true;
  }
  if (!pendingStepCount_ && !engine_.savePending() && engine_.bufferedSteps() && safe())
    engine_.flushBufferedSteps();
  fillTestSteps();
  const bool waking = updateDisplayPower(input);
  if (input.power && !waking && !dimmed() && safe()) sleepDisplay();
  const auto& clockState = engine_.view().clock;
  const bool sleepSlowClock =
      dimmed() && !clockDeferred_ &&
      (!clockState.calibrated ||
       (anchor_.trusted && clockState.trusted && !clockState.pending.active && !clockState.anomaly));
  const uint32_t clockInterval = sleepSlowClock ? 30000u : 1000u;
  if (engine_.ready() &&
      (waking || start - lastClock_ >= clockInterval ||
       (clockDeferred_ && safe() && !engine_.savePending()))) {
    pollClock(platform_.now());
  }
  const bool blockedInput = releaseGate_;
  const bool viewerWasActive = screen_.page == Page::Viewer;
  if (releaseGate_) {
    if (!input.held && (!input.any() || input.click || input.swipe)) releaseGate_ = false;
  } else if (!dimmed()) handle(input);
  if (releaseGate_ && !input.held && (input.click || input.swipe)) releaseGate_ = false;
  if (practiceCapture_.stage() != PracticeStage::Idle) {
    const auto outcome = practiceCapture_.tick(platform_.now());
    if (outcome.valid) startPracticeCapture(outcome);
  }
  syncPracticeView();
  syncPracticePage();
  if (engine_.ready() && !engine_.savePending()) engine_.tick(platform_.now(), readingAt(platform_.now()));
  if (screen_.page != Page::Battle || engine_.battleView().active ||
      engine_.battleView().result == Result::None) {
    battleEffectChecked_ = false;
  } else if (!engine_.savePending() && !battleEffectChecked_) {
    battleEffectChecked_ = true;
    const uint32_t finishNow = platform_.now();
    if (finishNow - engine_.battleView().settledMs >= 80u) {
      screen_.battleEffectStartMs = finishNow;
      screen_.battleEffectOverride = true;
      dirty_ = true;
    }
  }
  battleFeedback();
  tickCapture(platform_.now());
  tickEvolution(platform_.now(), input.held);
  syncPage();
  if (safe() && !engine_.savePending() && clockDeferred_ && engine_.ready()) pollClock(platform_.now());
  const bool timedPage = screen_.page == Page::Battle || screen_.page == Page::Practice ||
                         screen_.page == Page::Throw || screen_.page == Page::PracticeThrow ||
                         screen_.page == Page::Evolution || screen_.page == Page::EvolutionPreview;
  if (!dimmed() && safe() && platform_.now() - lastActivity_ >= 30000) sleepDisplay();
  if (!dimmed()) pollBattery(platform_.now());
  const uint32_t now = platform_.now();
  const bool sceneActive = !dimmed() && graphicsReady_ && screen_.page == Page::Home;
  dirty_ |= screens_.advanceScene(engine_.view().route, now, sceneActive);
  if (!dimmed() && graphicsReady_) {
    if (screen_.page == Page::Home) dirty_ |= screens_.advanceHome(engine_.view().partner, now);
    if (screen_.page == Page::Starter && screen_.selected < 3) {
      constexpr uint16_t kStarters[] = {1, 4, 7};
      dirty_ |= screens_.advancePreview(kStarters[screen_.selected], now);
    }
    if (screen_.page == Page::Encounter)
      dirty_ |= screens_.advancePreview(engine_.view().encounter.species, now);
    if (screen_.page == Page::Result && engine_.view().result == Result::Captured)
      dirty_ |= screens_.advanceResult(engine_.view().encounter.species, now);
    if (screen_.page == Page::PracticeResult && practiceCapture_.result() == Result::Captured)
      dirty_ |= screens_.advanceResult(practiceCapture_.species(), now);
    if (screen_.page == Page::Viewer && waking) {
      if (!viewer_screen::redraw(now)) { drawGraphicsError(screen_.battery, language()); ++metrics_.displayErrors; }
      if (screen_.testMode) viewer_screen::paintTestBadge();
    } else if (screen_.page == Page::Viewer && viewerWasActive && !releaseGate_ && !blockedInput) {
      viewer_screen::update(now);
      if (screen_.testMode) viewer_screen::paintTestBadge();
    } else {
      const bool periodicRedraw = timedPage && now - lastRender_ >= 30u;
      if (screen_.page != Page::Viewer && (dirty_ || periodicRedraw)) {
        if (waking) screens_.invalidate();
        if (!screens_.draw(screen_, engine_, practiceCapture_.battleView(), now)) ++metrics_.displayErrors;
        lastRender_ = now; dirty_ = false;
      }
    }
    metrics_.maxRenderMs = std::max(metrics_.maxRenderMs, platform_.now() - now);
  }
  if (waking) {
    if (!graphicsReady_) { drawGraphicsError(screen_.battery, language()); ++metrics_.displayErrors; }
    platform_.brightness(96);
  }
  const uint32_t checkpointNow = platform_.now();
  if (engine_.ready() && safe() && !engine_.savePending() && checkpointNow - lastCheckpoint_ >= 30000) {
    const uint32_t due = checkpointNow - lastCheckpoint_;
    const bool stepping = checkpointNow - lastStepEventMs_ < kStepActiveMs;
    const bool interacting = !dimmed() && (checkpointNow - lastActivity_ < kInputActiveDeferMs);
    if ((!stepping && !interacting) || due >= kCheckpointDeferralMs) {
      if (engine_.checkpoint() == CommandResult::Applied && screen_.page == Page::TestDiagnostics)
        dirty_ = true;
      lastCheckpoint_ = platform_.now();
    }
  }
}
} }
