#include "test_console.hpp"
#include "save_codec.hpp"
#include "large_object.hpp"
#include <array>
#include <cstddef>
#include <new>

namespace pokedex { namespace adventure {
namespace {
void starter(Save& s) {
  s.starter = s.partner = 1;
  s.rosterRevision = 1;
  setRegistered(s, 1);
  setOwned(s, 1);
}
void buildScenario(Save& s, TestScenario scenario, uint64_t sequence, i18n::Language language) {
  s.~Save();
  new (&s) Save();
  s.schema = kSchemaVersion;
  s.language = language;
  s.sequence = sequence;
  s.bootGeneration = 1;
  s.encounterTarget = 300;
  s.clock.calibrated = true;
  s.clock.dayHighWater = 20261022;
  s.clock.offsetMinutes = 0;
  s.today.dayKey = 20261022;
  s.today.epoch = 0;
  s.today.complete = true;
  if (scenario == TestScenario::AccountBalls) {
    starter(s);
    s.totalSteps = 2000;
    s.explorationCredit = 2000;
    s.ballsSpent = 1;
    s.progress[0].walked = 2000;
    return;
  }
  if (scenario == TestScenario::NearEncounter) {
    starter(s);
    s.totalSteps = 299;
    s.explorationCredit = 299;
    s.progress[0].walked = 299;
    return;
  }
  if (scenario == TestScenario::CurrentThrow) {
    starter(s);
    s.totalSteps = 800;
    s.explorationSpent = 300;
    s.explorationCredit = 500;
    s.progress[0].walked = 800;
    s.nextEncounterId = 2;
    s.phase = Phase::ThrowReady;
    s.result = Result::Won;
    Encounter& e = s.encounter;
    e.id = 1;
    e.species = 16;
    e.partner = s.partner;
    e.route = Route::Kanto;
    e.seed = 0x2468ace0u;
    e.ruleVersion = kRuleVersion;
    e.usedBalls = 1;
    e.attempts[0].used = true;
    e.attempts[0].timing = Timing::Miss;
    e.attempts[0].probability = 0;
    e.attempts[0].roll = throwRoll(e, 1, kRuleVersion);
    e.attempts[0].ruleVersion = kRuleVersion;
    return;
  }
  starter(s);
  s.totalSteps = 2000;
  s.explorationSpent = 500;
  s.explorationCredit = 1500;
  s.legacyChargedCount = 1;
  s.ballsSpent = 1;
  s.progress[0].walked = 2000;
  s.nextEncounterId = 2;
  s.phase = Phase::ThrowReady;
  s.result = Result::Won;
  Encounter& e = s.encounter;
  e.id = 1;
  e.species = 16;
  e.partner = s.partner;
  e.route = Route::Kanto;
  e.seed = 0x12345678u;
  e.ruleVersion = 1;
  e.usedBalls = 1;
  e.attempts[0].used = true;
  e.attempts[0].timing = Timing::Miss;
  e.attempts[0].probability = 0;
  e.attempts[0].roll = throwRoll(e, 1, 1);
  e.attempts[0].ruleVersion = 1;
}
}

bool TestConsole::seed(Store& store, TestModeHost& host, TestScenario scenario) {
  if (!host.testMode()) return false;
  host.setFault(TestFault::None);
  auto candidate = makeLargeObject<Save>();
  if (!candidate) return false;
  const LoadResult loaded = store.load(*candidate);
  uint64_t sequence = 0;
  i18n::Language language = i18n::Language::Chinese;
  if (loaded.status == LoadStatus::Loaded) {
    sequence = candidate->sequence;
    language = candidate->language;
  }
  else if (loaded.status != LoadStatus::Empty) {
    if (!host.enterTest(TestSeed::Blank)) return false;
  }
  if (sequence == UINT64_MAX) return false;
  buildScenario(*candidate, scenario, sequence + 1, language);
  if (!validate(*candidate)) return false;
  auto bytes = makeLargeObject<std::array<uint8_t, codec::maxEncodedSize>>();
  if (!bytes) return false;
  size_t length = 0;
  if (!codec::encode(*candidate, bytes->data(), bytes->size(), length)) return false;
  if (codec::decode(bytes->data(), length, *candidate) != codec::DecodeStatus::Ok ||
      !validate(*candidate)) return false;
  return store.commit(*candidate) == CommitStatus::Committed;
}

} }
