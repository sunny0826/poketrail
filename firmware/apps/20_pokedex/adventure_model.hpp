#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include "locale.hpp"

namespace pokedex { namespace adventure {
constexpr size_t kSpeciesCount = 649;
constexpr size_t kSpeciesBytes = (kSpeciesCount + 7) / 8;
constexpr size_t kEvolutionOptions = 7;
struct SpeciesCapacity { size_t count, bytes; };
constexpr SpeciesCapacity speciesCapacity(uint16_t schema) {
  return schema >= 1 && schema <= 2 ? SpeciesCapacity{151, 19} :
         schema >= 3 && schema <= 5 ? SpeciesCapacity{251, 32} :
         schema >= 6 && schema <= 11 ? SpeciesCapacity{649, 82} : SpeciesCapacity{0, 0};
}
constexpr size_t kRecentCount = 32;
constexpr size_t kHistoryCount = 14;
constexpr size_t kMaxInFlightEncounters = 32;
constexpr uint16_t kSchemaVersion = 11;
constexpr uint16_t kRuleVersion = 3;
constexpr uint16_t kLegacyEncounterMinSteps = 200;
constexpr uint16_t kLegacyEncounterMaxSteps = 500;
constexpr uint16_t kEncounterMinSteps = 1;
constexpr uint16_t kEncounterMaxSteps = 5000;
constexpr uint8_t kDailyEncounterLimit = 2;
constexpr uint32_t kLegacyEncounterSteps = 5000;
enum class Route : uint8_t { Forest, Coast, Cave, Kanto, Johto, Hoenn, Sinnoh, Unova };
constexpr uint8_t kRegionCount = 5;
constexpr bool isRegion(Route r) { return uint8_t(r) >= uint8_t(Route::Kanto) && uint8_t(r) <= uint8_t(Route::Unova); }
constexpr uint8_t regionIndex(Route r) { return uint8_t(uint8_t(r) - uint8_t(Route::Kanto)); }
constexpr Route regionAt(uint8_t index) { return Route(uint8_t(Route::Kanto) + index); }
constexpr Route lastStoredRoute(uint16_t schema) { return schema >= 7 ? Route::Unova : Route::Cave; }
enum class Phase : uint8_t { Walking, EncounterReady, Battle, ThrowReady, Resolved };
enum class Timing : uint8_t { Miss, Normal, Nice, Perfect };
enum class Action : uint8_t { Attack, Dodge, Both };
enum class Result : uint8_t { None, Won, Lost, Retreated, Captured, Escaped, Released, MigrationRetired };
enum class ClockChangeMode : uint8_t { Normal, TimezoneChange, RepairWrongDate };
enum class CommandResult : uint8_t {
  Applied, Duplicate, InvalidPhase, SavePending, StorageError, InvalidInput,
  NotReady, BufferFull, Deferred, NoBalls, TargetOwned, InsufficientProgress, Stale
};
struct ClockReading {
  bool trusted = false;
  int64_t utcSeconds = 0;
  int16_t offsetMinutes = 0;
  uint32_t dayKey = 0;
  uint32_t bootGeneration = 0;
  uint32_t monotonicMs = 0;
  uint32_t calibrationEpoch = 0;
};
struct Stamp {
  bool timeKnown = false;
  bool dayComplete = false;
  int64_t utcSeconds = 0;
  int16_t offsetMinutes = 0;
  uint32_t dayKey = 0;
  uint32_t bootGeneration = 0;
  uint32_t monotonicMs = 0;
  uint32_t calibrationEpoch = 0;
  uint64_t dailySteps = 0;
  uint64_t totalSteps = 0;
};
struct SpeciesProgress { uint64_t walked = 0, spent = 0; };
struct EvolveRequest { uint16_t from = 0, to = 0; uint64_t rosterRevision = 0; };
struct EvolutionReceipt { EvolveRequest request; uint64_t cost = 0; Stamp at; };
struct EvolutionOption { uint16_t target = 0; uint32_t cost = 0; CommandResult status = CommandResult::InvalidInput; };
struct EvolutionView {
  uint16_t from = 0; uint64_t revision = 0, walked = 0, available = 0;
  std::array<EvolutionOption, kEvolutionOptions> options; uint8_t count = 0;
};
struct Achievement { bool reached = false; Stamp first; };
struct Capture {
  uint16_t species = 0;
  Route route = Route::Forest;
  Stamp at;
  uint8_t achievementMask = 0;
};
struct DayBucket {
  uint32_t dayKey = 0;
  uint32_t epoch = 0;
  uint64_t steps = 0;
  bool complete = false;
  uint8_t encounters = 0;
  std::array<Achievement, 3> milestones;
};
struct ClockChangePending {
  bool active = false;
  uint64_t transactionId = 0;
  int64_t targetUtcSeconds = 0;
  int16_t targetOffsetMinutes = 0;
  uint32_t targetDayKey = 0;
  ClockChangeMode mode = ClockChangeMode::Normal;
};
struct ClockState {
  bool calibrated = false;
  bool trusted = false;
  bool anomaly = false;
  int16_t offsetMinutes = 0;
  uint32_t dayHighWater = 0;
  uint32_t calibrationEpoch = 0;
  ClockReading anchor;
  ClockChangePending pending;
};
struct AttemptKey {
  uint64_t encounterId;
  uint8_t attemptIndex;
  AttemptKey(uint64_t id = 0, uint8_t index = 0) : encounterId(id), attemptIndex(index) {}
};
struct ThrowAttempt {
  bool used = false;
  Timing timing = Timing::Miss;
  uint8_t probability = 0;
  uint8_t roll = 0;
  bool captured = false;
  uint16_t ruleVersion = kRuleVersion;
};
struct Encounter {
  uint64_t id = 0;
  uint16_t species = 0;
  uint16_t partner = 0;
  Route route = Route::Forest;
  uint32_t seed = 0;
  uint16_t ruleVersion = kRuleVersion;
  uint8_t usedBalls = 0;
  uint8_t legacyFreeAttempts = 0;
  std::array<ThrowAttempt, 2> attempts;
};
struct Save {
  std::array<uint8_t, kSpeciesBytes> registered = {{0}};
  std::array<SpeciesProgress, kSpeciesCount> progress;
  uint64_t rewardBaseSteps = 0, ballsSpent = 0, legacyChargedCount = 0;
  uint8_t voidedLegacyCount = 0;
  uint64_t rosterRevision = 0;
  EvolutionReceipt lastEvolution;
  uint16_t schema = kSchemaVersion;
  i18n::Language language = i18n::Language::Chinese;
  uint64_t sequence = 0;
  uint16_t starter = 0;
  uint16_t partner = 0;
  Route route = Route::Kanto;
  std::array<uint8_t, kSpeciesBytes> owned = {{0}};
  std::array<uint32_t, kSpeciesCount> captureCounts = {{0}};
  std::array<Capture, kSpeciesCount> firstCapture;
  uint64_t totalSteps = 0;
  uint64_t explorationCredit = 0;
  uint64_t explorationSpent = 0;
  uint16_t encounterTarget = 0;
  uint64_t undatedSteps = 0;
  bool stepsIncomplete = false;
  DayBucket today;
  std::array<DayBucket, kHistoryCount> history;
  uint8_t historySize = 0;
  uint64_t bestDaySteps = 0;
  std::array<Capture, kRecentCount> recent;
  uint8_t recentSize = 0;
  std::array<Achievement, 3> dailyFirst;
  std::array<Achievement, 3> lifetime;
  ClockState clock;
  uint32_t bootGeneration = 0;
  uint64_t lastStepBatch = 0;
  uint64_t nextEncounterId = 1;
  Phase phase = Phase::Walking;
  Result result = Result::None;
  Encounter encounter;
  std::array<Encounter, kMaxInFlightEncounters - 1> encounterQueue;
  uint8_t encounterQueueSize = 0;
};
struct StepEvent {
  uint16_t partner = 0;
  uint64_t batchId = 0;
  ClockReading clock;
};
bool registered(const Save&, uint16_t);
void setRegistered(Save&, uint16_t);
uint64_t availableBalls(const Save&);
unsigned capturedSpeciesCount(const Save&);
unsigned pendingEncounterCount(const Save&);
bool owns(const Save&, uint16_t species);
void setOwned(Save&, uint16_t species);
bool clockKnown(const Save&);
bool validDayKey(uint32_t);
bool validReading(const ClockReading&);
bool consistentReading(const ClockReading& anchor, const ClockReading&, bool allowLate);
bool validate(const Save&);
uint32_t mixRandom(uint32_t);
uint16_t nextEncounterTarget(uint32_t seed);
uint8_t throwRoll(const Encounter&, uint8_t attemptIndex, uint16_t attemptRuleVersion);
uint8_t captureProbability(uint16_t ruleVersion, bool rare, Timing);
Stamp makeStamp(const Save&, const ClockReading&);
} }
