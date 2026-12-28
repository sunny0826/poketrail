#pragma once
#include "adventure.hpp"
#include "encounter_catalog.hpp"
#include "save_codec.hpp"
#include "calendar.hpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
using namespace pokedex::adventure;
static unsigned checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while(0)
inline std::vector<uint8_t> encoded(const Save& s) {
  std::vector<uint8_t> b(codec::maxEncodedSize);size_t n=0;
  CHECK(codec::encode(s,b.data(),b.size(),n));b.resize(n);return b;
}
struct MemoryStore : Store {
  std::vector<uint8_t> disk,attempt; bool before=false,after=false;unsigned commits=0;
  LoadResult load(Save& out) override {
    if(disk.empty())return LoadResult(LoadStatus::Empty);
    return LoadResult(codec::decode(disk.data(),disk.size(),out)==codec::DecodeStatus::Ok?LoadStatus::Loaded:LoadStatus::Corrupt);
  }
  CommitStatus commit(const Save& s) override {
    ++commits;attempt=encoded(s);if(before)return CommitStatus::IoError;
    disk=attempt;return after?CommitStatus::IoError:CommitStatus::Committed;
  }
};
inline ClockReading clockFor(const Engine& e) {
  ClockReading r; r.bootGeneration=e.view().bootGeneration;
  const Save& s=e.view();
  if(!s.clock.calibrated||s.clock.anomaly||s.clock.pending.active||!s.today.dayKey)return r;
  r.trusted=true; r.offsetMinutes=s.clock.offsetMinutes; r.calibrationEpoch=s.clock.calibrationEpoch;
  if(s.clock.anchor.trusted&&s.clock.anchor.dayKey==s.today.dayKey&&
     s.clock.anchor.calibrationEpoch==s.clock.calibrationEpoch&&
     s.clock.anchor.offsetMinutes==s.clock.offsetMinutes){
    r.utcSeconds=s.clock.anchor.utcSeconds; r.dayKey=s.clock.anchor.dayKey; r.monotonicMs=s.clock.anchor.monotonicMs;
    return r;
  }
  const uint32_t day=s.today.dayKey;
  pokedex::calendar::CivilTime civil={int(day/10000),int(day/100%100),int(day%100),12,0,0};
  if(!pokedex::calendar::toUtc(civil,s.clock.offsetMinutes,r.utcSeconds))return ClockReading();
  r.dayKey=day; r.monotonicMs=s.clock.anchor.monotonicMs;
  return r;
}
inline void trustClock(Engine& e) {
  if(e.ready()&&!e.view().clock.trusted){ClockReading r=clockFor(e);if(r.trusted)e.adoptClock(r);}
}
inline void advanceDay(Engine& e) {
  ClockReading next=clockFor(e);
  CHECK(next.trusted);
  next.utcSeconds+=86400; next.monotonicMs+=86400000u;
  pokedex::calendar::CivilTime local={};
  CHECK(pokedex::calendar::fromUtc(next.utcSeconds,next.offsetMinutes,local));
  CHECK(pokedex::calendar::dayKey(local,next.dayKey));
  CHECK(e.observeClock(next)==CommandResult::Applied);
}
inline void walkToEncounter(Engine& e, uint32_t seed=123) {
  trustClock(e);
  for(unsigned guard=0;guard<6000&&e.view().phase==Phase::Walking;++guard){
    StepEvent x;x.batchId=e.view().lastStepBatch+1;x.clock=clockFor(e);x.partner=e.view().partner;
    CHECK(e.observeSteps(&x,1,seed)==CommandResult::Applied);
  }
  CHECK(e.view().phase==Phase::EncounterReady);
}
inline CommandResult steps(Engine& e,unsigned count,uint16_t partner) {
  trustClock(e);
  for(unsigned i=0;i<count;++i){StepEvent x;x.batchId=e.view().lastStepBatch+1;x.clock=clockFor(e);x.partner=partner;
    const auto r=e.observeSteps(&x,1,123);if(r!=CommandResult::Applied)return r;}
  return CommandResult::Applied;
}
inline void total(Save& s,uint64_t n) {
  s.totalSteps=s.undatedSteps=s.explorationCredit=n;
  const uint64_t limits[]={10000,50000,100000};
  for(unsigned i=0;i<3;++i)if(n>=limits[i]){s.lifetime[i].reached=true;s.lifetime[i].first.bootGeneration=1;s.lifetime[i].first.totalSteps=limits[i];}
}
inline std::unique_ptr<Save> fixture(uint16_t partner,uint64_t n=0) {
  std::unique_ptr<Save> s(new Save);s->sequence=1;s->bootGeneration=1;s->starter=1;s->partner=partner;
  s->rosterRevision=1;s->encounterTarget=300;setRegistered(*s,1);setRegistered(*s,partner);setOwned(*s,partner);total(*s,n);
  s->clock.calibrated=true; s->clock.trusted=true; s->clock.offsetMinutes=0; s->clock.dayHighWater=20261022;
  s->clock.anchor.trusted=true; s->clock.anchor.utcSeconds=1792670400LL; s->clock.anchor.offsetMinutes=0;
  s->clock.anchor.dayKey=20261022; s->clock.anchor.bootGeneration=1; s->clock.anchor.calibrationEpoch=0;
  s->clock.anchor.monotonicMs=0;
  s->today.dayKey=20261022; s->today.epoch=0; s->today.complete=true;
  CHECK(validate(*s));return s;
}
inline EvolveRequest request(const Engine& e,uint16_t from,uint16_t to) {
  EvolveRequest r;r.from=from;r.to=to;r.rosterRevision=e.view().rosterRevision;return r;
}
inline void win(Engine& e) {
  CHECK(e.startBattle(0)==CommandResult::Applied);
  while(e.view().phase==Phase::Battle){const uint32_t t=e.battleView().targetMs;
    CHECK(e.press(e.battleView().expected,t)==CommandResult::Applied);
    if(e.view().phase==Phase::Battle)CHECK(e.tick(t+181,clockFor(e))==CommandResult::Applied);}
  CHECK(e.view().phase==Phase::ThrowReady);
}
