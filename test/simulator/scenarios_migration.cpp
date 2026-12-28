#include "driver.hpp"

namespace simulator { namespace e2e {
void scenarioMigration(Driver& d,const std::string& phase) {
  if(phase=="schema6" || phase=="schema6-reload") { scenarioSchema6Upgrade(d,phase); return; }
  if(phase=="schema10-queue" || phase=="schema10-queue-reload") {
    d.frames();
    d.check(d.save().schema==kSchemaVersion && d.save().schema==11,"schema10 queue migrates to current schema");
    d.check(d.save().encounterQueueSize==0,"schema10 queue is cleared");
    for(const auto& q:d.save().encounterQueue) d.check(!q.id&&!q.species,"cleared queue slots are empty");
    d.check(d.save().nextEncounterId==2 && d.save().encounter.id==1 && d.save().encounter.species==4,
            "migration keeps only the current encounter with its id");
    d.check(d.save().phase==Phase::EncounterReady && d.save().explorationCredit==0 &&
            d.save().explorationSpent==900 && d.save().today.encounters==0,
            "migration zeroes active exploration credit and daily counters");
    d.check(d.screen().page==Page::Home,"migrated active encounter opens on home");
    d.shot("schema10-queue-migrated");
    d.state("migration-final"); d.close(); return;
  }
  d.check(d.save().schema==kSchemaVersion,"legacy bytes upgraded to current schema");
  if(phase=="activity") {
    d.check(d.save().totalSteps==6293 && d.save().explorationCredit==1293,"frozen activity archive preserves accounting");
    d.check(d.save().phase==Phase::Walking && d.save().encounter.id==0,"obsolete activity encounter retired");
    d.state("activity-upgraded"); d.shot("activity-upgraded"); d.close(); return;
  }
  if(phase=="rule2" || phase=="rule2-reload") {
    d.check(d.save().encounter.ruleVersion==3 && d.save().ballsSpent==0,"historical rule2 upgraded to unlimited rule3");
    if(phase=="rule2") {
      if(d.screen().page==Page::DateWelcome) { d.select(0); d.select(7); d.frames(); }
      d.check(d.screen().page==Page::Throw,"upgraded encounter opens the throw page after date setup");
      d.check(d.save().encounter.id==1 && d.save().totalSteps==5000,"historical encounter and accounts preserved");
      d.throwBall(false); d.finishCapture(); d.throwBall(false); d.finishCapture();
      d.check(d.save().encounter.usedBalls==2 && d.save().result==Result::Escaped && d.save().ballsSpent==0,"upgraded throws do not debit inventory");
      d.select(0); d.walkToEncounter();
    }
    d.check(d.save().phase==Phase::EncounterReady && d.save().encounter.id==2 && d.save().encounter.ruleVersion==3,"next rule3 encounter persists");
    d.state("rule2-upgraded"); d.shot("rule2-upgraded"); d.close(); return;
  }
  if(phase=="reload") {
    d.check(d.save().encounter.ruleVersion==1,"the released legacy encounter keeps its old rule");
    d.check(d.save().result==Result::Released && d.save().ballsSpent==0,
            "the legacy release persists without spending a ball");
    d.check(d.save().encounter.usedBalls==1,"the earlier legacy attempt survives the release");
    d.state("migration-reloaded"); d.close(); return;
  }
  d.frames();
  if(d.screen().page==Page::DateWelcome) { d.select(0); d.select(7); d.frames(); }
  d.check(d.save().encounter.ruleVersion==1 && d.save().encounter.usedBalls==1,"frozen v1 in-flight encounter retains old attempt");
  d.check(availableBalls(d.save())==0,"legacy inventory begins empty");
  d.check(d.screen().page==Page::Throw,"legacy encounter reaches the throw page");
  d.check(d.screen().command!=CommandResult::NoBalls,"the empty stock does not block the page itself");
  d.advance(3000);
  d.check(!d.runtime().engine().throwView().active && d.save().encounter.usedBalls==1,
          "waiting on the legacy throw page starts no window and spends no attempt");
  d.key(SDL_SCANCODE_LEFT,true);
  d.key(SDL_SCANCODE_RIGHT,true);
  d.key(SDL_SCANCODE_RIGHT,false);
  d.key(SDL_SCANCODE_LEFT,false);
  d.check(d.screen().page==Page::Result && d.save().result==Result::Released,
          "the legacy exit button ends the encounter instead of trapping the player");
  d.check(d.save().ballsSpent==0 && d.save().encounter.usedBalls==1,
          "ending the legacy encounter spends no ball and keeps the earlier attempt");
  d.state("migration-final"); d.shot("migration-final"); d.close();
}
} }
