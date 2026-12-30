// RIFTWATCH / 裂隙守望 -- deterministic, engine-independent tower-defense rules.
// C++17, integer-only simulation at 20 Hz. No RNG, clocks, floating point or
// third-party dependencies. The Unreal layer is a presenter/input adapter.
#pragma once

#include <cstdint>
#include <vector>

namespace rift {

constexpr int kCols = 16;
constexpr int kRows = 10;
constexpr int kCell = 1000;
constexpr int kTickHz = 20;
constexpr int kTotalWaves = 20;
constexpr int kStartCredits = 240;
constexpr int kStartLives = 20;
constexpr int kSellPercent = 70;
constexpr int kPathLength = 29000;

enum class TowerKind { Ballista = 0, Mortar, Frost, Arc };
constexpr int kTowerKindCount = 4;

enum class EnemyKind { Grunt = 0, Runner, Brute, Boss };
constexpr int kEnemyKindCount = 4;

enum class TargetMode { First = 0, Strongest, Nearest };
constexpr int kTargetModeCount = 3;

enum class Phase { Build = 0, Wave = 1, Victory = 2, Defeat = 3 };

struct TowerSpec {
  const char* name;
  int cost;
  int upgradeCost[2];
  int damage[3];
  int range[3];
  int interval[3];
  int splash[3];
  int slowPct[3];
  int slowTicks[3];
  int chain;
  int jumpRange[3];
};

struct EnemySpec {
  const char* name;
  int hp;
  int speed;
  int armor;
  int bounty;
  int leak;
  int slowResistPct;
  int radius;
};

const TowerSpec& towerSpec(TowerKind kind);
const EnemySpec& enemySpec(EnemyKind kind);

struct Tower {
  int id = 0;
  TowerKind kind = TowerKind::Ballista;
  int x = 0;
  int y = 0;
  int level = 1;
  TargetMode mode = TargetMode::First;
  int cooldown = 0;
  int spent = 0;
  int lastFireTick = -1;
};

struct Enemy {
  int id = 0;
  EnemyKind kind = EnemyKind::Grunt;
  int pathDist = 0;
  int hp = 0;
  int maxHp = 0;
  int slowPct = 0;
  int slowTicks = 0;
  bool alive = true;
};

struct Projectile {
  bool homing = true;
  TowerKind sourceKind = TowerKind::Ballista;
  int targetId = 0;
  int tx = 0;
  int ty = 0;
  int damage = 0;
  int splash = 0;
  int timer = 0;
};

struct Spawn {
  int tick = 0;
  EnemyKind kind = EnemyKind::Grunt;
};

struct WaveGroup {
  EnemyKind kind = EnemyKind::Grunt;
  int count = 0;
  int interval = 1;
  int delay = 0;
};

struct WaveDef {
  int count = 0;
  WaveGroup groups[4];
};

// 1-based wave lookup. Returns an empty definition outside 1..kTotalWaves.
const WaveDef& waveDef(int wave);
int waveBonus(int wave);

bool isPathCell(int x, int y);
int pathLength();
void pathPosition(int dist, int& x, int& y);
int towerPosX(const Tower& t);
int towerPosY(const Tower& t);
void enemyPosition(const Enemy& e, int& x, int& y);
int distanceSq(int ax, int ay, int bx, int by);
int damageAfterArmor(int raw, EnemyKind kind);
const char* targetModeName(TargetMode mode);

struct Game {
  Game();

  void reset();

  Phase phase = Phase::Build;
  int tick = 0;
  int wave = 0;          // most recently started wave, 0 before wave 1
  int waveTick = 0;      // ticks elapsed in the current wave
  int wavesCleared = 0;
  int credits = kStartCredits;
  int lives = kStartLives;
  int totalKills = 0;
  int totalLeaks = 0;
  int nextTowerId = 1;
  int nextEnemyId = 1;

  std::vector<Tower> towers;
  std::vector<Enemy> enemies;
  std::vector<Projectile> projectiles;
  std::vector<Spawn> spawnQueue;
  int spawnIndex = 0;

  // Player commands. Each returns false and writes a static reason on refusal.
  bool buildTower(int x, int y, TowerKind kind, const char** reason = nullptr);
  bool upgradeTower(int id, const char** reason = nullptr);
  bool sellTower(int id, const char** reason = nullptr);
  bool cycleTarget(int id, const char** reason = nullptr);
  bool startWave(const char** reason = nullptr);

  // Advance exactly one simulation tick. No-op unless phase == Wave.
  void step();
  void stepN(int n);

  // Queries used by the presenter, tests and deterministic bots.
  int towerIndexById(int id) const;
  int towerIdAt(int x, int y) const;
  bool cellOccupied(int x, int y) const;
  bool isCellBuildable(int x, int y) const;
  int upgradeCost(const Tower& t) const;
  int sellValue(const Tower& t) const;
  int rawDamage(const Tower& t) const;
  int enemyIndexById(int id) const;
  int pickTarget(const Tower& t, TargetMode mode) const;
  int liveEnemyCount() const;

  // Test hook: spawn an enemy at an exact path distance. Normal play uses the
  // wave schedule only. This does not touch credits, waves or tick counters.
  int spawnEnemyForTest(EnemyKind kind, int pathDist);

  // FNV-1a 64-bit digest of every gameplay-relevant field, in fixed order.
  std::uint64_t hash() const;

private:
  void spawnEnemy(EnemyKind kind, int pathDist);
  void updateTowers();
  void updateProjectiles();
  void applyDamage(Enemy& e, int raw, bool ignoreArmor);
  void applySlow(Enemy& e, int pct, int ticks);
  int findJumpTarget(int fromX, int fromY, int jumpRange,
                     const std::vector<int>& hitIds) const;
  void cleanup();
  void completeWave();
};

}  // namespace rift
