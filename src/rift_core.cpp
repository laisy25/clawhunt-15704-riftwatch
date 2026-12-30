#include "rift_core.h"

#include <algorithm>
#include <climits>

namespace rift {

namespace {

const TowerSpec kTowerSpecs[kTowerKindCount] = {
    // name, cost, upgradeCost[2], damage[3], range[3], interval[3],
    // splash[3], slowPct[3], slowTicks[3], chain, jumpRange[3]
    {"Ballista", 70, {60, 95}, {22, 34, 52}, {3000, 3300, 3600}, {11, 10, 9},
     {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, {0, 0, 0}},
    {"Mortar", 110, {90, 140}, {40, 62, 92}, {4800, 5000, 5200}, {40, 37, 34},
     {1300, 1400, 1500}, {0, 0, 0}, {0, 0, 0}, 0, {0, 0, 0}},
    {"Frost", 90, {75, 110}, {6, 10, 15}, {2400, 2600, 2800}, {20, 19, 18},
     {0, 0, 0}, {30, 40, 50}, {36, 40, 44}, 0, {0, 0, 0}},
    {"Arc", 140, {110, 170}, {20, 30, 42}, {2800, 3000, 3200}, {24, 22, 20},
     {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 3, {1500, 1600, 1700}},
};

const EnemySpec kEnemySpecs[kEnemyKindCount] = {
    // name, hp, speed, armor, bounty, leak, slowResistPct, radius
    {"Grunt", 70, 60, 0, 12, 1, 0, 350},
    {"Runner", 45, 95, 0, 11, 1, 0, 300},
    {"Brute", 250, 42, 6, 28, 2, 0, 450},
    {"Boss", 3000, 34, 10, 160, 10, 50, 700},
};

const WaveDef kWaves[kTotalWaves] = {
    // 1
    {1, {{EnemyKind::Grunt, 4, 18, 0}, {}, {}, {}}},
    // 2
    {1, {{EnemyKind::Grunt, 6, 16, 0}, {}, {}, {}}},
    // 3
    {2, {{EnemyKind::Grunt, 5, 15, 0}, {EnemyKind::Runner, 4, 14, 40}, {}, {}}},
    // 4
    {2, {{EnemyKind::Grunt, 7, 14, 0}, {EnemyKind::Runner, 5, 12, 60}, {}, {}}},
    // 5
    {3, {{EnemyKind::Brute, 1, 1, 0}, {EnemyKind::Grunt, 7, 14, 20}, {EnemyKind::Runner, 6, 12, 70}, {}}},
    // 6
    {3, {{EnemyKind::Grunt, 9, 13, 0}, {EnemyKind::Runner, 7, 11, 50}, {EnemyKind::Brute, 2, 90, 30}, {}}},
    // 7
    {2, {{EnemyKind::Brute, 3, 80, 0}, {EnemyKind::Grunt, 7, 13, 20}, {}, {}}},
    // 8
    {3, {{EnemyKind::Grunt, 9, 12, 0}, {EnemyKind::Runner, 8, 11, 40}, {EnemyKind::Brute, 3, 85, 30}, {}}},
    // 9
    {3, {{EnemyKind::Brute, 4, 75, 0}, {EnemyKind::Runner, 9, 10, 30}, {EnemyKind::Grunt, 8, 12, 80}, {}}},
    // 10
    {4, {{EnemyKind::Boss, 1, 1, 0}, {EnemyKind::Grunt, 7, 12, 30}, {EnemyKind::Brute, 3, 80, 70}, {EnemyKind::Runner, 6, 10, 110}}},
    // 11
    {3, {{EnemyKind::Grunt, 10, 11, 0}, {EnemyKind::Runner, 10, 10, 40}, {EnemyKind::Brute, 3, 80, 80}, {}}},
    // 12
    {3, {{EnemyKind::Brute, 5, 70, 0}, {EnemyKind::Grunt, 9, 12, 20}, {EnemyKind::Runner, 9, 10, 60}, {}}},
    // 13
    {3, {{EnemyKind::Grunt, 12, 10, 0}, {EnemyKind::Runner, 10, 9, 40}, {EnemyKind::Brute, 4, 75, 70}, {}}},
    // 14
    {3, {{EnemyKind::Brute, 6, 65, 0}, {EnemyKind::Runner, 12, 9, 30}, {EnemyKind::Grunt, 10, 10, 50}, {}}},
    // 15
    {4, {{EnemyKind::Grunt, 12, 10, 0}, {EnemyKind::Runner, 10, 9, 30}, {EnemyKind::Brute, 5, 70, 60}, {EnemyKind::Boss, 1, 1, 150}}},
    // 16
    {3, {{EnemyKind::Brute, 7, 60, 0}, {EnemyKind::Grunt, 12, 10, 20}, {EnemyKind::Runner, 12, 9, 40}, {}}},
    // 17
    {3, {{EnemyKind::Grunt, 14, 9, 0}, {EnemyKind::Runner, 12, 8, 40}, {EnemyKind::Brute, 6, 65, 60}, {}}},
    // 18
    {2, {{EnemyKind::Brute, 8, 58, 0}, {EnemyKind::Runner, 14, 8, 20}, {}, {}}},
    // 19
    {4, {{EnemyKind::Grunt, 14, 9, 0}, {EnemyKind::Runner, 12, 8, 40}, {EnemyKind::Brute, 7, 60, 60}, {EnemyKind::Boss, 1, 1, 140}}},
    // 20
    {4, {{EnemyKind::Boss, 2, 100, 0}, {EnemyKind::Brute, 8, 55, 30}, {EnemyKind::Runner, 14, 8, 60}, {EnemyKind::Grunt, 12, 9, 90}}},
};

const int kWayX[8] = {-500, 2500, 2500, 7500, 7500, 11500, 11500, 16500};
const int kWayY[8] = {4500, 4500, 2500, 2500, 7500, 7500, 2500, 2500};
const int kCum[8] = {0, 3000, 5000, 10000, 15000, 19000, 24000, 29000};

int axpy(int origin, int delta, int dist, int length) {
  return origin + (delta * dist) / length;
}

void hashU64(std::uint64_t& h, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    h ^= (value >> (i * 8)) & 0xffULL;
    h *= 1099511628211ULL;
  }
}

}  // namespace

const TowerSpec& towerSpec(TowerKind kind) {
  const int k = static_cast<int>(kind);
  if (k < 0 || k >= kTowerKindCount) return kTowerSpecs[0];
  return kTowerSpecs[k];
}

const EnemySpec& enemySpec(EnemyKind kind) {
  const int k = static_cast<int>(kind);
  if (k < 0 || k >= kEnemyKindCount) return kEnemySpecs[0];
  return kEnemySpecs[k];
}

const WaveDef& waveDef(int wave) {
  static const WaveDef empty;
  if (wave < 1 || wave > kTotalWaves) return empty;
  return kWaves[wave - 1];
}

int waveBonus(int wave) {
  if (wave < 1 || wave > kTotalWaves) return 0;
  return 25 + 4 * wave;
}

bool isPathCell(int x, int y) {
  if (x < 0 || x >= kCols || y < 0 || y >= kRows) return false;
  return (y == 4 && x <= 2) ||
         (x == 2 && y >= 2 && y <= 4) ||
         (y == 2 && x >= 2 && x <= 7) ||
         (x == 7 && y >= 2 && y <= 7) ||
         (y == 7 && x >= 7 && x <= 11) ||
         (x == 11 && y >= 2 && y <= 7) ||
         (y == 2 && x >= 11 && x <= 15);
}

int pathLength() { return kPathLength; }

void pathPosition(int dist, int& x, int& y) {
  if (dist <= 0) {
    x = kWayX[0];
    y = kWayY[0];
    return;
  }
  if (dist >= kPathLength) {
    x = kWayX[7];
    y = kWayY[7];
    return;
  }
  for (int i = 0; i < 7; ++i) {
    if (dist <= kCum[i + 1]) {
      const int len = kCum[i + 1] - kCum[i];
      const int local = dist - kCum[i];
      x = axpy(kWayX[i], kWayX[i + 1] - kWayX[i], local, len);
      y = axpy(kWayY[i], kWayY[i + 1] - kWayY[i], local, len);
      return;
    }
  }
  x = kWayX[7];
  y = kWayY[7];
}

int towerPosX(const Tower& t) { return t.x * kCell + kCell / 2; }
int towerPosY(const Tower& t) { return t.y * kCell + kCell / 2; }

void enemyPosition(const Enemy& e, int& x, int& y) {
  pathPosition(e.pathDist, x, y);
}

int distanceSq(int ax, int ay, int bx, int by) {
  const int dx = ax - bx;
  const int dy = ay - by;
  return dx * dx + dy * dy;
}

int damageAfterArmor(int raw, EnemyKind kind) {
  const int d = raw - enemySpec(kind).armor;
  return d < 1 ? 1 : d;
}

const char* targetModeName(TargetMode mode) {
  switch (mode) {
    case TargetMode::First: return "First";
    case TargetMode::Strongest: return "Strongest";
    case TargetMode::Nearest: return "Nearest";
  }
  return "First";
}

Game::Game() { reset(); }

void Game::reset() {
  phase = Phase::Build;
  tick = 0;
  wave = 0;
  waveTick = 0;
  wavesCleared = 0;
  credits = kStartCredits;
  lives = kStartLives;
  totalKills = 0;
  totalLeaks = 0;
  nextTowerId = 1;
  nextEnemyId = 1;
  towers.clear();
  enemies.clear();
  projectiles.clear();
  spawnQueue.clear();
  spawnIndex = 0;
}

int Game::towerIndexById(int id) const {
  for (std::size_t i = 0; i < towers.size(); ++i) {
    if (towers[i].id == id) return static_cast<int>(i);
  }
  return -1;
}

int Game::towerIdAt(int x, int y) const {
  for (const Tower& t : towers) {
    if (t.x == x && t.y == y) return t.id;
  }
  return 0;
}

bool Game::cellOccupied(int x, int y) const { return towerIdAt(x, y) != 0; }

bool Game::isCellBuildable(int x, int y) const {
  if (x < 0 || x >= kCols || y < 0 || y >= kRows) return false;
  return !isPathCell(x, y);
}

int Game::upgradeCost(const Tower& t) const {
  if (t.level < 1 || t.level >= 3) return 0;
  return towerSpec(t.kind).upgradeCost[t.level - 1];
}

int Game::sellValue(const Tower& t) const { return (t.spent * kSellPercent) / 100; }

int Game::rawDamage(const Tower& t) const {
  return towerSpec(t.kind).damage[t.level - 1];
}

int Game::enemyIndexById(int id) const {
  for (std::size_t i = 0; i < enemies.size(); ++i) {
    if (enemies[i].id == id) return static_cast<int>(i);
  }
  return -1;
}

int Game::liveEnemyCount() const {
  int n = 0;
  for (const Enemy& e : enemies) {
    if (e.alive) ++n;
  }
  return n;
}

bool Game::buildTower(int x, int y, TowerKind kind, const char** reason) {
  const auto fail = [&](const char* why) {
    if (reason) *reason = why;
    return false;
  };
  if (phase == Phase::Victory || phase == Phase::Defeat) return fail("game_over");
  const int kindIndex = static_cast<int>(kind);
  if (kindIndex < 0 || kindIndex >= kTowerKindCount) return fail("invalid_kind");
  if (x < 0 || x >= kCols || y < 0 || y >= kRows) return fail("invalid_cell");
  if (isPathCell(x, y)) return fail("path_cell");
  if (cellOccupied(x, y)) return fail("occupied");
  const TowerSpec& spec = towerSpec(kind);
  if (credits < spec.cost) return fail("insufficient_funds");

  Tower t;
  t.id = nextTowerId++;
  t.kind = kind;
  t.x = x;
  t.y = y;
  t.level = 1;
  t.mode = TargetMode::First;
  t.cooldown = 0;
  t.spent = spec.cost;
  t.lastFireTick = -1;
  towers.push_back(t);
  credits -= spec.cost;
  if (reason) *reason = "";
  return true;
}

bool Game::upgradeTower(int id, const char** reason) {
  const auto fail = [&](const char* why) {
    if (reason) *reason = why;
    return false;
  };
  if (phase == Phase::Victory || phase == Phase::Defeat) return fail("game_over");
  const int idx = towerIndexById(id);
  if (idx < 0) return fail("no_tower");
  Tower& t = towers[static_cast<std::size_t>(idx)];
  if (t.level >= 3) return fail("max_level");
  const int cost = upgradeCost(t);
  if (credits < cost) return fail("insufficient_funds");
  credits -= cost;
  t.spent += cost;
  ++t.level;
  if (reason) *reason = "";
  return true;
}

bool Game::sellTower(int id, const char** reason) {
  const auto fail = [&](const char* why) {
    if (reason) *reason = why;
    return false;
  };
  if (phase == Phase::Victory || phase == Phase::Defeat) return fail("game_over");
  const int idx = towerIndexById(id);
  if (idx < 0) return fail("no_tower");
  credits += sellValue(towers[static_cast<std::size_t>(idx)]);
  towers.erase(towers.begin() + idx);
  if (reason) *reason = "";
  return true;
}

bool Game::cycleTarget(int id, const char** reason) {
  const auto fail = [&](const char* why) {
    if (reason) *reason = why;
    return false;
  };
  if (phase == Phase::Victory || phase == Phase::Defeat) return fail("game_over");
  const int idx = towerIndexById(id);
  if (idx < 0) return fail("no_tower");
  Tower& t = towers[static_cast<std::size_t>(idx)];
  t.mode = static_cast<TargetMode>((static_cast<int>(t.mode) + 1) % kTargetModeCount);
  if (reason) *reason = "";
  return true;
}

bool Game::startWave(const char** reason) {
  const auto fail = [&](const char* why) {
    if (reason) *reason = why;
    return false;
  };
  if (phase == Phase::Victory || phase == Phase::Defeat) return fail("game_over");
  if (phase != Phase::Build) return fail("wrong_phase");
  if (wave >= kTotalWaves) return fail("all_waves_done");

  ++wave;
  phase = Phase::Wave;
  waveTick = 0;
  spawnQueue.clear();
  spawnIndex = 0;
  const WaveDef& wd = waveDef(wave);
  for (int g = 0; g < wd.count; ++g) {
    const WaveGroup& group = wd.groups[g];
    for (int i = 0; i < group.count; ++i) {
      Spawn s;
      s.tick = group.delay + i * group.interval;
      s.kind = group.kind;
      spawnQueue.push_back(s);
    }
  }
  std::stable_sort(spawnQueue.begin(), spawnQueue.end(),
                   [](const Spawn& a, const Spawn& b) { return a.tick < b.tick; });
  if (reason) *reason = "";
  return true;
}

void Game::spawnEnemy(EnemyKind kind, int pathDist) {
  Enemy e;
  e.id = nextEnemyId++;
  e.kind = kind;
  e.pathDist = pathDist;
  e.maxHp = enemySpec(kind).hp;
  e.hp = e.maxHp;
  e.slowPct = 0;
  e.slowTicks = 0;
  e.alive = true;
  enemies.push_back(e);
}

int Game::spawnEnemyForTest(EnemyKind kind, int pathDist) {
  const int id = nextEnemyId;
  spawnEnemy(kind, pathDist);
  return id;
}

int Game::pickTarget(const Tower& t, TargetMode mode) const {
  const int tx = towerPosX(t);
  const int ty = towerPosY(t);
  const int range = towerSpec(t.kind).range[t.level - 1];
  const int rangeSq = range * range;

  int best = -1;
  int bestPrimary = INT_MIN;
  int bestPath = -1;
  int bestId = INT_MAX;

  for (std::size_t i = 0; i < enemies.size(); ++i) {
    const Enemy& e = enemies[i];
    if (!e.alive) continue;
    int ex = 0;
    int ey = 0;
    enemyPosition(e, ex, ey);
    const int d2 = distanceSq(tx, ty, ex, ey);
    if (d2 > rangeSq) continue;

    int primary = 0;
    switch (mode) {
      case TargetMode::First: primary = e.pathDist; break;
      case TargetMode::Strongest: primary = e.hp; break;
      case TargetMode::Nearest: primary = -d2; break;
    }
    bool better = false;
    if (primary > bestPrimary) {
      better = true;
    } else if (primary == bestPrimary) {
      if (e.pathDist > bestPath) {
        better = true;
      } else if (e.pathDist == bestPath && e.id < bestId) {
        better = true;
      }
    }
    if (better) {
      best = static_cast<int>(i);
      bestPrimary = primary;
      bestPath = e.pathDist;
      bestId = e.id;
    }
  }
  return best;
}

int Game::findJumpTarget(int fromX, int fromY, int jumpRange,
                         const std::vector<int>& hitIds) const {
  const int jumpSq = jumpRange * jumpRange;
  int best = -1;
  int bestDist = INT_MAX;
  int bestPath = -1;
  int bestId = INT_MAX;
  for (std::size_t i = 0; i < enemies.size(); ++i) {
    const Enemy& e = enemies[i];
    if (!e.alive) continue;
    bool already = false;
    for (int id : hitIds) {
      if (id == e.id) {
        already = true;
        break;
      }
    }
    if (already) continue;
    int ex = 0;
    int ey = 0;
    enemyPosition(e, ex, ey);
    const int d2 = distanceSq(fromX, fromY, ex, ey);
    if (d2 > jumpSq) continue;
    bool better = false;
    if (d2 < bestDist) {
      better = true;
    } else if (d2 == bestDist) {
      if (e.pathDist > bestPath) {
        better = true;
      } else if (e.pathDist == bestPath && e.id < bestId) {
        better = true;
      }
    }
    if (better) {
      best = static_cast<int>(i);
      bestDist = d2;
      bestPath = e.pathDist;
      bestId = e.id;
    }
  }
  return best;
}

void Game::applyDamage(Enemy& e, int raw, bool ignoreArmor) {
  if (!e.alive) return;
  const int dmg = ignoreArmor ? raw : damageAfterArmor(raw, e.kind);
  e.hp -= dmg;
  if (e.hp <= 0) {
    e.hp = 0;
    e.alive = false;
    credits += enemySpec(e.kind).bounty;
    ++totalKills;
  }
}

void Game::applySlow(Enemy& e, int pct, int ticks) {
  if (!e.alive) return;
  const int resist = enemySpec(e.kind).slowResistPct;
  const int effective = (pct * (100 - resist)) / 100;
  if (effective <= 0) return;
  if (effective >= e.slowPct) {
    e.slowPct = effective;
    if (ticks > e.slowTicks) e.slowTicks = ticks;
  } else if (ticks > e.slowTicks) {
    e.slowTicks = ticks;
  }
}

void Game::updateTowers() {
  for (Tower& t : towers) {
    if (t.cooldown > 0) --t.cooldown;
    if (t.cooldown > 0) continue;

    const TowerSpec& spec = towerSpec(t.kind);
    const int lvl = t.level - 1;
    const int tx = towerPosX(t);
    const int ty = towerPosY(t);

    if (t.kind == TowerKind::Frost) {
      const int rangeSq = spec.range[lvl] * spec.range[lvl];
      bool any = false;
      for (const Enemy& e : enemies) {
        if (!e.alive) continue;
        int ex = 0;
        int ey = 0;
        enemyPosition(e, ex, ey);
        if (distanceSq(tx, ty, ex, ey) <= rangeSq) {
          any = true;
          break;
        }
      }
      if (!any) continue;
      for (Enemy& e : enemies) {
        if (!e.alive) continue;
        int ex = 0;
        int ey = 0;
        enemyPosition(e, ex, ey);
        if (distanceSq(tx, ty, ex, ey) <= rangeSq) {
          applyDamage(e, spec.damage[lvl], false);
          if (e.alive) applySlow(e, spec.slowPct[lvl], spec.slowTicks[lvl]);
        }
      }
      t.cooldown = spec.interval[lvl];
      t.lastFireTick = tick;
      continue;
    }

    const int idx = pickTarget(t, t.mode);
    if (idx < 0) continue;
    Enemy& primary = enemies[static_cast<std::size_t>(idx)];

    if (t.kind == TowerKind::Arc) {
      std::vector<int> hitIds;
      int cx = 0;
      int cy = 0;
      enemyPosition(primary, cx, cy);
      const int primaryId = primary.id;
      applyDamage(primary, spec.damage[lvl], true);
      hitIds.push_back(primaryId);
      for (int k = 1; k < spec.chain; ++k) {
        const int jump = findJumpTarget(cx, cy, spec.jumpRange[lvl], hitIds);
        if (jump < 0) break;
        Enemy& e = enemies[static_cast<std::size_t>(jump)];
        int ex = 0;
        int ey = 0;
        enemyPosition(e, ex, ey);
        const int eid = e.id;
        const int pct = (k == 1) ? 60 : 35;
        applyDamage(e, (spec.damage[lvl] * pct) / 100, true);
        hitIds.push_back(eid);
        cx = ex;
        cy = ey;
      }
      t.cooldown = spec.interval[lvl];
      t.lastFireTick = tick;
      continue;
    }

    if (t.kind == TowerKind::Ballista) {
      Projectile p;
      p.homing = true;
      p.sourceKind = t.kind;
      p.targetId = primary.id;
      p.tx = 0;
      p.ty = 0;
      p.damage = spec.damage[lvl];
      p.splash = 0;
      p.timer = 3;
      projectiles.push_back(p);
      t.cooldown = spec.interval[lvl];
      t.lastFireTick = tick;
      continue;
    }

    if (t.kind == TowerKind::Mortar) {
      int ex = 0;
      int ey = 0;
      enemyPosition(primary, ex, ey);
      Projectile p;
      p.homing = false;
      p.sourceKind = t.kind;
      p.targetId = 0;
      p.tx = ex;
      p.ty = ey;
      p.damage = spec.damage[lvl];
      p.splash = spec.splash[lvl];
      p.timer = 14;
      projectiles.push_back(p);
      t.cooldown = spec.interval[lvl];
      t.lastFireTick = tick;
      continue;
    }
  }
}

void Game::updateProjectiles() {
  for (std::size_t i = 0; i < projectiles.size();) {
    Projectile& p = projectiles[i];
    --p.timer;
    if (p.timer > 0) {
      ++i;
      continue;
    }
    if (p.homing) {
      const int idx = enemyIndexById(p.targetId);
      if (idx >= 0 && enemies[static_cast<std::size_t>(idx)].alive) {
        applyDamage(enemies[static_cast<std::size_t>(idx)], p.damage, false);
      }
    } else {
      const int splashSq = p.splash * p.splash;
      for (Enemy& e : enemies) {
        if (!e.alive) continue;
        int ex = 0;
        int ey = 0;
        enemyPosition(e, ex, ey);
        if (distanceSq(p.tx, p.ty, ex, ey) <= splashSq) {
          applyDamage(e, p.damage, false);
        }
      }
    }
    projectiles.erase(projectiles.begin() + static_cast<std::ptrdiff_t>(i));
  }
}

void Game::cleanup() {
  for (std::size_t i = 0; i < enemies.size();) {
    if (!enemies[i].alive) {
      enemies.erase(enemies.begin() + static_cast<std::ptrdiff_t>(i));
    } else {
      ++i;
    }
  }
}

void Game::completeWave() {
  ++wavesCleared;
  credits += waveBonus(wave);
  spawnQueue.clear();
  spawnIndex = 0;
  phase = (wave >= kTotalWaves) ? Phase::Victory : Phase::Build;
}

void Game::step() {
  if (phase != Phase::Wave) return;
  ++tick;
  ++waveTick;

  while (spawnIndex < static_cast<int>(spawnQueue.size()) &&
         spawnQueue[static_cast<std::size_t>(spawnIndex)].tick <= waveTick) {
    spawnEnemy(spawnQueue[static_cast<std::size_t>(spawnIndex)].kind, 0);
    ++spawnIndex;
  }

  bool defeated = false;
  for (Enemy& e : enemies) {
    if (!e.alive) continue;
    const EnemySpec& es = enemySpec(e.kind);
    int speed = (es.speed * (100 - e.slowPct)) / 100;
    if (speed < 1) speed = 1;
    e.pathDist += speed;
    if (e.slowTicks > 0) {
      --e.slowTicks;
      if (e.slowTicks == 0) e.slowPct = 0;
    }
    if (e.pathDist >= kPathLength) {
      e.alive = false;
      ++totalLeaks;
      lives -= es.leak;
      if (lives <= 0) {
        lives = 0;
        phase = Phase::Defeat;
        defeated = true;
        break;
      }
    }
  }

  if (!defeated) {
    updateTowers();
    updateProjectiles();
    cleanup();
    if (phase == Phase::Wave && spawnIndex >= static_cast<int>(spawnQueue.size()) &&
        enemies.empty() && projectiles.empty()) {
      completeWave();
    }
  } else {
    cleanup();
  }
}

void Game::stepN(int n) {
  for (int i = 0; i < n; ++i) step();
}

std::uint64_t Game::hash() const {
  std::uint64_t h = 14695981039346656037ULL;
  const auto add = [&h](std::uint64_t v) { hashU64(h, v); };
  const auto addSigned = [&add](int v) { add(static_cast<std::uint64_t>(static_cast<std::int64_t>(v))); };

  addSigned(static_cast<int>(phase));
  addSigned(tick);
  addSigned(wave);
  addSigned(waveTick);
  addSigned(wavesCleared);
  addSigned(credits);
  addSigned(lives);
  addSigned(totalKills);
  addSigned(totalLeaks);
  addSigned(nextTowerId);
  addSigned(nextEnemyId);
  addSigned(spawnIndex);

  add(spawnQueue.size());
  for (const Spawn& s : spawnQueue) {
    addSigned(s.tick);
    addSigned(static_cast<int>(s.kind));
  }
  add(towers.size());
  for (const Tower& t : towers) {
    addSigned(t.id);
    addSigned(static_cast<int>(t.kind));
    addSigned(t.x);
    addSigned(t.y);
    addSigned(t.level);
    addSigned(static_cast<int>(t.mode));
    addSigned(t.cooldown);
    addSigned(t.spent);
    addSigned(t.lastFireTick);
  }
  add(enemies.size());
  for (const Enemy& e : enemies) {
    addSigned(e.id);
    addSigned(static_cast<int>(e.kind));
    addSigned(e.pathDist);
    addSigned(e.hp);
    addSigned(e.maxHp);
    addSigned(e.slowPct);
    addSigned(e.slowTicks);
    addSigned(e.alive ? 1 : 0);
  }
  add(projectiles.size());
  for (const Projectile& p : projectiles) {
    addSigned(p.homing ? 1 : 0);
    addSigned(static_cast<int>(p.sourceKind));
    addSigned(p.targetId);
    addSigned(p.tx);
    addSigned(p.ty);
    addSigned(p.damage);
    addSigned(p.splash);
    addSigned(p.timer);
  }
  return h;
}

}  // namespace rift
