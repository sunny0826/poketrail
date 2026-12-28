#include "support/adventure_test/harness.hpp"

static std::vector<uint8_t> encodeBytes(const Save& s) {
  std::vector<uint8_t> out(codec::maxEncodedSize);
  size_t n = 0;
  CHECK(codec::encode(s, out.data(), out.size(), n));
  out.resize(n);
  return out;
}

static void singleEncounterAndDailyLimit() {
  World w(true);
  const uint16_t firstTarget = w.e.view().encounterTarget;
  CHECK(firstTarget >= kEncounterMinSteps && firstTarget <= kEncounterMaxSteps);
  w.steps(firstTarget - 1);
  CHECK(w.e.view().phase == Phase::Walking && w.e.view().explorationCredit == firstTarget - 1);
  w.steps(1);
  const Save& s = w.e.view();
  CHECK(s.phase == Phase::EncounterReady && s.explorationCredit == 0);
  CHECK(s.explorationSpent == firstTarget && s.today.encounters == 1);
  CHECK(s.encounterQueueSize == 0 && pendingEncounterCount(s) == 1);
  const uint64_t totalAtTrigger = s.totalSteps;
  const uint64_t walkedAtTrigger = s.progress[0].walked;
  w.steps(100);
  CHECK(w.e.view().phase == Phase::EncounterReady && w.e.view().explorationCredit == 0);
  CHECK(w.e.view().totalSteps == totalAtTrigger + 100);
  CHECK(w.e.view().progress[0].walked == walkedAtTrigger + 100);
  CHECK(w.e.view().today.steps == firstTarget + 100);
  CHECK(w.e.retreat() == CommandResult::Applied);
  CHECK(w.e.acknowledgeResult(w.e.view().encounter.id, 7) == CommandResult::Applied);
  CHECK(w.e.view().phase == Phase::Walking && !w.e.view().encounter.id);
  CHECK(w.e.view().explorationCredit == 0);
  w.walkToEncounter();
  CHECK(w.e.view().phase == Phase::EncounterReady && w.e.view().today.encounters == 2);
  CHECK(w.e.view().encounterQueueSize == 0);
  CHECK(w.e.retreat() == CommandResult::Applied);
  CHECK(w.e.acknowledgeResult(w.e.view().encounter.id, 7) == CommandResult::Applied);
  const uint64_t totalBeforeLimit = w.e.view().totalSteps;
  w.steps(6000);
  CHECK(w.e.view().phase == Phase::Walking && w.e.view().today.encounters == 2);
  CHECK(w.e.view().explorationCredit == 0 && w.e.view().explorationSpent > firstTarget);
  CHECK(w.e.view().totalSteps == totalBeforeLimit + 6000);
  w.now += 86400000u;
  CHECK(w.e.observeClock(w.clock()) == CommandResult::Applied);
  CHECK(w.e.view().today.encounters == 0 && w.e.view().history[0].encounters == 2);
  CHECK(w.e.view().today.steps == 0 && w.e.view().explorationCredit == 0);
  w.walkToEncounter();
  CHECK(w.e.view().phase == Phase::EncounterReady && w.e.view().today.encounters == 1);
  CHECK(w.e.view().explorationSpent > firstTarget);
  std::puts("PASS single encounter, paused exploration, daily limit and cross-day reset");
}

static void batchCrossingResetsCredit() {
  World w(true);
  const uint16_t target = w.e.view().encounterTarget;
  w.steps(target - 1);
  CHECK(w.e.view().explorationCredit == target - 1);
  w.store.failBefore = true;
  StepEvent events[5];
  for (unsigned i = 0; i < 5; ++i) {
    w.now += 500;
    events[i].batchId = w.e.view().lastStepBatch + 1 + i;
    events[i].partner = w.e.view().partner;
    events[i].clock = w.clock();
  }
  CHECK(w.e.observeSteps(events, 5, 9) == CommandResult::StorageError);
  CHECK(w.e.view().phase == Phase::Walking && w.e.view().totalSteps == target - 1);
  w.store.failBefore = false;
  CHECK(w.e.retrySave() == CommandResult::Applied);
  CHECK(w.e.view().phase == Phase::EncounterReady && w.e.view().explorationCredit == 0);
  CHECK(w.e.view().explorationSpent == target);
  CHECK(w.e.view().totalSteps == target + 4);
  CHECK(w.e.view().today.encounters == 1 && w.e.view().today.steps == target + 4);
  CHECK(w.e.view().progress[0].walked == target + 4);
  std::puts("PASS batch crossing target keeps no post-trigger credit");
}

static void timeUnknownPausesExploration() {
  World w(false);
  w.steps(50);
  CHECK(w.e.view().totalSteps == 50 && w.e.view().undatedSteps == 50);
  CHECK(w.e.view().explorationCredit == 0 && w.e.view().phase == Phase::Walking);
  CHECK(w.e.view().today.encounters == 0);
  w.calibrate();
  w.steps(1);
  const bool triggered = w.e.view().phase == Phase::EncounterReady;
  CHECK(triggered ? (w.e.view().explorationCredit == 0 && w.e.view().explorationSpent == 1)
                  : w.e.view().explorationCredit == 1);
  std::puts("PASS unknown time pauses exploration credit and encounters");
}

static std::unique_ptr<Save> schema10EncounterSave() {
  std::unique_ptr<Save> s(new Save);
  s->schema = 10; s->sequence = 12; s->bootGeneration = 4;
  s->starter = s->partner = 1; s->rosterRevision = 1;
  setRegistered(*s, 1); setOwned(*s, 1);
  s->route = Route::Kanto; s->encounterTarget = 300;
  s->totalSteps = 3000; s->undatedSteps = 3000;
  s->explorationSpent = 900; s->explorationCredit = 2100;
  s->nextEncounterId = 4; s->phase = Phase::EncounterReady;
  s->encounter.id = 1; s->encounter.species = 4; s->encounter.partner = 1;
  s->encounter.route = Route::Kanto; s->encounter.seed = 77;
  s->encounterQueueSize = 2;
  for (size_t i = 0; i < 2; ++i) {
    Encounter& e = s->encounterQueue[i];
    e.id = 2 + i; e.species = i ? 13 : 10; e.partner = 1;
    e.route = Route::Kanto; e.seed = 100 + uint32_t(i);
  }
  s->clock.calibrated = true; s->clock.trusted = true; s->clock.offsetMinutes = 0;
  s->clock.dayHighWater = 20261022;
  s->clock.anchor.trusted = true; s->clock.anchor.utcSeconds = 1792670400LL;
  s->clock.anchor.offsetMinutes = 0; s->clock.anchor.dayKey = 20261022;
  s->clock.anchor.bootGeneration = 1; s->clock.anchor.calibrationEpoch = 0;
  s->today.dayKey = 20261022; s->today.epoch = 0; s->today.complete = true;
  CHECK(validate(*s));
  return s;
}

static void schema10QueueMigration() {
  auto s = schema10EncounterSave();
  const auto bytes = encodeBytes(*s);
  MemoryStore store; store.disk = bytes;
  Engine e(store);
  CHECK(e.begin() == CommandResult::Applied);
  const Save& m = e.view();
  CHECK(m.schema == kSchemaVersion && m.schema == 11);
  CHECK(m.encounterQueueSize == 0);
  for (const auto& q : m.encounterQueue) CHECK(!q.id && !q.species);
  CHECK(m.nextEncounterId == 2 && m.encounter.id == 1 && m.encounter.species == 4);
  CHECK(m.phase == Phase::EncounterReady && m.explorationCredit == 0 && m.explorationSpent == 900);
  CHECK(m.today.encounters == 0 && m.historySize == 0);
  CHECK(validate(m));

  Save walking = *s;
  walking.phase = Phase::Walking; walking.encounter = Encounter();
  walking.encounterQueueSize = 0; walking.nextEncounterId = 1;
  for (auto& q : walking.encounterQueue) q = Encounter();
  walking.explorationSpent = 0; walking.explorationCredit = 3000;
  CHECK(validate(walking));
  MemoryStore ws; ws.disk = encodeBytes(walking);
  Engine we(ws);
  CHECK(we.begin() == CommandResult::Applied);
  CHECK(we.view().schema == 11 && we.view().explorationCredit == 3000 &&
        we.view().explorationSpent == 0);

  Save bad = m; bad.encounterQueueSize = 1; CHECK(!validate(bad));
  bad = m; bad.encounterQueue[0].id = 9; CHECK(!validate(bad));
  bad = m; bad.today.encounters = 3; CHECK(!validate(bad));
  bad = m; bad.today.encounters = 2; CHECK(!validate(bad));
  bad = m; bad.today.encounters = 1; CHECK(validate(bad));
  bad = m; bad.encounterTarget = 0; CHECK(!validate(bad));
  bad = m; bad.encounterTarget = 5001; CHECK(!validate(bad));
  bad = m; bad.explorationCredit = 2101; CHECK(!validate(bad));
  bad = m; bad.explorationSpent = 0; CHECK(!validate(bad));
  bad = m; bad.history[0].dayKey = 20261021; bad.history[0].encounters = 3;
  bad.historySize = 1; CHECK(!validate(bad));
  std::puts("PASS schema10 queue migration clears queue, keeps current encounter and schema11 ledger rules");
}

static void schema11Codec() {
  Save s;
  s.schema = 11; s.sequence = 3; s.bootGeneration = 1;
  s.starter = s.partner = 1; s.rosterRevision = 1;
  setRegistered(s, 1); setOwned(s, 1);
  s.totalSteps = 10; s.explorationSpent = 3; s.explorationCredit = 0;
  s.encounterTarget = 2; s.nextEncounterId = 4;
  s.clock.calibrated = true; s.clock.trusted = true; s.clock.offsetMinutes = 0;
  s.clock.dayHighWater = 20261022;
  s.clock.anchor.trusted = true; s.clock.anchor.utcSeconds = 1792670400LL;
  s.clock.anchor.offsetMinutes = 0; s.clock.anchor.dayKey = 20261022;
  s.clock.anchor.bootGeneration = 1; s.clock.anchor.calibrationEpoch = 0;
  s.today.dayKey = 20261022; s.today.epoch = 0; s.today.complete = true;
  s.today.encounters = 1;
  s.history[0].dayKey = 20261021; s.history[0].epoch = 0; s.history[0].complete = true;
  s.history[0].encounters = 2; s.historySize = 1;
  CHECK(validate(s));
  const auto bytes = encodeBytes(s);
  CHECK(bytes[codec::kSchema11LanguageOffset] == 0);
  Save back;
  CHECK(codec::decode(bytes.data(), bytes.size(), back) == codec::DecodeStatus::Ok);
  CHECK(back.today.encounters == 1 && back.history[0].encounters == 2);
  CHECK(encodeBytes(back) == bytes);
  Save english = s; english.language = pokedex::i18n::Language::English;
  const auto englishBytes = encodeBytes(english);
  CHECK(englishBytes[codec::kSchema11LanguageOffset] == 1);
  std::puts("PASS schema11 codec serializes today and history encounter counts");
}

int main() {
  (void)&seedFor;
  singleEncounterAndDailyLimit();
  batchCrossingResetsCredit();
  timeUnknownPausesExploration();
  schema10QueueMigration();
  schema11Codec();
  std::printf("encounter rules: %u checks passed\n", checks);
}
