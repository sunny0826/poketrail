#include "driver.hpp"
#include "../../simulator/storage.hpp"
#include "encounter_catalog.hpp"
#include "save_codec.hpp"
#include <stdexcept>
#include <vector>

namespace simulator { namespace e2e {
namespace {
void knownClock(Save& s) {
  s.clock.calibrated = true; s.clock.trusted = true; s.clock.offsetMinutes = 480;
  s.clock.dayHighWater = 20261031;
  s.clock.anchor.trusted = true; s.clock.anchor.utcSeconds = 1793376000LL;
  s.clock.anchor.offsetMinutes = 480; s.clock.anchor.dayKey = 20261031;
  s.clock.anchor.bootGeneration = 1; s.clock.anchor.calibrationEpoch = 0;
  s.today.dayKey = 20261031; s.today.epoch = 0; s.today.complete = true;
}
}
void makeFixture(const std::string& requested, const std::string& directory) {
  const bool english = requested.compare(0, 8, "english-") == 0;
  const std::string name = english ? requested.substr(8) : requested;
  if (name == "blank") return;
  if (name == "language-corrupt" || name == "language-future") {
    Storage storage(directory);
    std::vector<uint8_t> bytes(24, 0);
    if (name == "language-future") {
      bytes[0] = 'A'; bytes[1] = 'V'; bytes[2] = 'D'; bytes[3] = '1'; bytes[4] = 99;
    }
    if (!storage.write(0, bytes.data(), bytes.size()) || !storage.write(1, bytes.data(), bytes.size()))
      throw std::runtime_error("cannot write unavailable-language fixture");
    FILE* clock = std::fopen((directory + "/clock.txt").c_str(), "w");
    if (!clock) throw std::runtime_error("cannot write fixture clock");
    std::fputs("0\n", clock); std::fclose(clock); return;
  }
  Save s; s.sequence=1; s.bootGeneration=1; s.encounterTarget=300;
  s.starter=s.partner=1; s.rosterRevision=1; setRegistered(s,1); setOwned(s,1);
  if (name == "clock-midnight") {
    // Uncalibrated starter for the date-gate and midnight-crossing journey.
  } else if (name == "capture-fixed") {
    s.route = Route::Kanto;
    s.totalSteps = 500; s.undatedSteps = 500; s.explorationSpent = 500; s.explorationCredit = 0;
    s.nextEncounterId = 2; s.phase = Phase::EncounterReady;
    auto& e = s.encounter; e.id = 1; e.species = 72; e.partner = 1; e.route = Route::Kanto; e.seed = 34;
    s.today.encounters = 1;
    knownClock(s);
  } else if (name == "schema10-queue") {
    s.schema = 10; s.route = Route::Kanto;
    s.totalSteps = s.undatedSteps = 3000;
    s.explorationSpent = 900; s.explorationCredit = 2100;
    s.nextEncounterId = 4; s.phase = Phase::EncounterReady;
    auto& e = s.encounter; e.id = 1; e.species = 4; e.partner = 1; e.route = Route::Kanto; e.seed = 77;
    s.encounterQueueSize = 2;
    for (size_t i = 0; i < 2; ++i) {
      Encounter& q = s.encounterQueue[i];
      q.id = 2 + uint64_t(i); q.species = i ? 13 : 10; q.partner = 1;
      q.route = Route::Kanto; q.seed = 100 + uint32_t(i);
    }
    knownClock(s);
  } else if (name == "throw" || name == "battle" || name == "legacy") {
    s.totalSteps=800; s.explorationSpent=300; s.explorationCredit=500; s.progress[0].walked=800;
    s.nextEncounterId=2; s.phase=name == "battle" ? Phase::EncounterReady : Phase::ThrowReady;
    s.result=name == "battle" ? Result::None : Result::Won;
    auto& e=s.encounter; e.id=1; e.species=72; e.partner=1; e.route=Route::Kanto; e.seed=0x2468ace0u;
    if(name=="legacy") { e.ruleVersion=1; s.totalSteps=2000; s.explorationCredit=1700; s.progress[0].walked=2000; }
  } else if (name == "evolution" || name == "target-owned" || name == "edges") {
    s.totalSteps=7800; s.explorationCredit=7800; s.progress[0].walked=7600;
    setRegistered(s,2); s.progress[1].walked=200; setRegistered(s,4); setOwned(s,4);
    if(name=="target-owned") setOwned(s,2);
    if(name=="edges") for(unsigned id : {133u,439u,649u}) { setRegistered(s,id); setOwned(s,id); }
  } else if (name == "history-evolution" || name == "history-branches") {
    s.totalSteps=s.explorationCredit=8000; s.progress[0].walked=8000;
    const uint16_t last=name == "history-branches" ? 251 : kSpeciesCount;
    for (uint16_t id=1; id<=last; ++id) {
      if (!ordinaryEncounter(id)) continue;
      if (name == "history-branches" && (id==25 || id==106 || id==107 || id==172 || id==236)) continue;
      setRegistered(s,id);
    }
    if (name == "history-branches") {
      setRegistered(s,26);
      setRegistered(s,237); setOwned(s,237); s.partner=237; s.route=Route::Johto;
    }
  } else if (name == "history-pending") {
    s.totalSteps=8000; s.explorationSpent=300; s.explorationCredit=7700;
    s.progress[0].walked=8000; s.progress[0].spent=7500;
    s.owned.fill(0); setOwned(s,2); setRegistered(s,2); s.partner=2;
    s.nextEncounterId=2; s.phase=Phase::ThrowReady; s.result=Result::Won;
    auto& e=s.encounter; e.id=1; e.species=1; e.partner=2; e.route=Route::Kanto; e.seed=0x2468ace0u;
  } else if (name == "sinnoh-done") {
    unsigned captures=0;
    for(uint16_t id=387; id<=493; ++id) {
      if(!ordinaryEncounter(id)) continue;
      setRegistered(s,id); setOwned(s,id); s.captureCounts[id-1]=1;
      Capture& c=s.firstCapture[id-1]; c.species=id; c.route=Route::Sinnoh;
      c.at.bootGeneration=1; c.at.totalSteps=++captures*250;
    }
    s.explorationCredit=400; s.explorationSpent=captures*250;
    s.totalSteps=s.undatedSteps=s.explorationSpent+s.explorationCredit; s.progress[0].walked=s.totalSteps;
    s.nextEncounterId=captures+1; s.route=Route::Sinnoh;
  } else if (name != "starter" && name != "clock") throw std::runtime_error("unknown fixture: " + name);
  if (name != "clock-midnight") knownClock(s);
  if (english) {
    s.language = pokedex::i18n::Language::English;
    if (name == "edges") for (uint16_t id : {115, 160}) { setRegistered(s, id); setOwned(s, id); }
  }
  if (!validate(s)) throw std::runtime_error("fixture semantic validation failed: " + name);
  std::vector<uint8_t> bytes(codec::maxEncodedSize); size_t length=0; Save decoded;
  if(!codec::encode(s,bytes.data(),bytes.size(),length) || codec::decode(bytes.data(),length,decoded)!=codec::DecodeStatus::Ok || !validate(decoded))
    throw std::runtime_error("fixture codec validation failed");
  Storage storage(directory); FileStore store(storage);
  if(store.commit(s)!=CommitStatus::Committed || store.load(decoded).status!=LoadStatus::Loaded || !validate(decoded))
    throw std::runtime_error("fixture FileStore verification failed");
}
} }
