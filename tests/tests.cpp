// RIFTWATCH / 裂隙守望 -- native executable checks for the rule kernel.
// Build:
//   g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -I src tests/tests.cpp src/rift_core.cpp -o bin/rift_tests.exe
#include "rift_core.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace rift;

static int gPass = 0;
static int gFail = 0;
static int gTest = 0;

static void beginTest(const char* name) {
  ++gTest;
  std::printf("TEST %02d %s\n", gTest, name);
}

static void check(bool ok, const char* expr, int line) {
  if (ok) {
    ++gPass;
  } else {
    ++gFail;
    std::printf("  FAIL line %d: %s\n", line, expr);
  }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

static bool reasonIs(const char* why, const char* expected) {
  return why != nullptr && std::strcmp(why, expected) == 0;
}

static void openTestWave(Game& g, int wave = 1) {
  g.phase = Phase::Wave;
  g.wave = wave;
  g.waveTick = 0;
  g.spawnQueue.clear();
  g.spawnQueue.push_back({1000000000, EnemyKind::Grunt});
  g.spawnIndex = 0;
}

static int addTower(Game& g, int x, int y, TowerKind kind) {
  g.credits = 1000000;
  const char* why = "unset";
  const bool ok = g.buildTower(x, y, kind, &why);
  CHECK(ok);
  if (!ok) std::printf("  build failed at %d,%d: %s\n", x, y, why);
  return ok ? g.towers.back().id : 0;
}

static Enemy* enemyById(Game& g, int id) {
  const int idx = g.enemyIndexById(id);
  return idx >= 0 ? &g.enemies[static_cast<std::size_t>(idx)] : nullptr;
}

static void runWaveToEnd(Game& g, int maxTicks = 2000000) {
  int n = 0;
  while (g.phase == Phase::Wave && n < maxTicks) {
    g.step();
    ++n;
  }
  CHECK(g.phase != Phase::Wave);
}

int main() {
  std::printf("RIFTWATCH core checks (build %s %s)\n", __DATE__, __TIME__);

  // ---------------------------------------------------------------- map
  beginTest("map, path geometry and buildable cells");
  {
    int pathCells = 0;
    for (int y = 0; y < kRows; ++y) {
      for (int x = 0; x < kCols; ++x) {
        if (isPathCell(x, y)) ++pathCells;
      }
    }
    CHECK(pathCells == 28);
    CHECK(kCols * kRows - pathCells == 132);
    CHECK(kPathLength == 29000);
    CHECK(pathLength() == 29000);

    int x = 0, y = 0;
    pathPosition(0, x, y);
    CHECK(x == -500 && y == 4500);
    pathPosition(3000, x, y);
    CHECK(x == 2500 && y == 4500);
    pathPosition(5000, x, y);
    CHECK(x == 2500 && y == 2500);
    pathPosition(10000, x, y);
    CHECK(x == 7500 && y == 2500);
    pathPosition(15000, x, y);
    CHECK(x == 7500 && y == 7500);
    pathPosition(19000, x, y);
    CHECK(x == 11500 && y == 7500);
    pathPosition(24000, x, y);
    CHECK(x == 11500 && y == 2500);
    pathPosition(29000, x, y);
    CHECK(x == 16500 && y == 2500);

    CHECK(isPathCell(0, 4));
    CHECK(isPathCell(2, 2));
    CHECK(isPathCell(7, 4));
    CHECK(isPathCell(15, 2));
    CHECK(!isPathCell(3, 3));
    CHECK(!isPathCell(2, 5));
    CHECK(!isPathCell(-1, 4));
    CHECK(isPathCell(2, 2));
    CHECK(kCols == 16 && kRows == 10);

    // Every sampled point that is inside the board must lie in a cell that
    // the path mask marks as path. This catches a waypoint/sprite mismatch.
    int offMask = 0;
    for (int d = 0; d <= kPathLength; d += 50) {
      pathPosition(d, x, y);
      if (x < 0 || x >= kCols * kCell || y < 0 || y >= kRows * kCell) continue;
      if (!isPathCell(x / kCell, y / kCell)) ++offMask;
    }
    CHECK(offMask == 0);
  }

  // ------------------------------------------------------ initial state
  beginTest("initial state, reset and default tower modes");
  {
    Game g;
    CHECK(g.phase == Phase::Build);
    CHECK(g.tick == 0 && g.wave == 0 && g.waveTick == 0);
    CHECK(g.wavesCleared == 0);
    CHECK(g.credits == kStartCredits);
    CHECK(g.lives == kStartLives);
    CHECK(g.totalKills == 0 && g.totalLeaks == 0);
    CHECK(g.towers.empty() && g.enemies.empty() && g.projectiles.empty());
    CHECK(g.nextTowerId == 1 && g.nextEnemyId == 1);
    CHECK(g.spawnQueue.empty() && g.spawnIndex == 0);
    CHECK(g.buildTower(3, 3, TowerKind::Ballista));
    CHECK(g.towers.size() == 1);
    CHECK(g.towers[0].mode == TargetMode::First);
    CHECK(g.towers[0].level == 1);
    CHECK(g.towers[0].spent == 70);
    g.reset();
    CHECK(g.towers.empty());
    CHECK(g.credits == kStartCredits);
    CHECK(g.phase == Phase::Build);
    CHECK(g.tick == 0);
  }

  // ---------------------------------------------------------- wave data
  beginTest("wave table totals, bosses and bonus sum");
  {
    const int expectedCounts[kTotalWaves] = {4, 6, 9, 12, 14, 18, 10, 20, 21, 17,
                                              23, 23, 26, 28, 28, 31, 32, 22, 34, 36};
    int total = 0;
    int bosses = 0;
    int bonusSum = 0;
    int expectedLeak = 0;
    for (int w = 1; w <= kTotalWaves; ++w) {
      const WaveDef& wd = waveDef(w);
      int n = 0;
      for (int i = 0; i < wd.count; ++i) {
        n += wd.groups[i].count;
        if (wd.groups[i].kind == EnemyKind::Boss) bosses += wd.groups[i].count;
        expectedLeak += wd.groups[i].count * enemySpec(wd.groups[i].kind).leak;
      }
      CHECK(n == expectedCounts[w - 1]);
      total += n;
      bonusSum += waveBonus(w);
    }
    CHECK(total == 414);
    CHECK(bosses == 5);
    CHECK(bonusSum == 1340);
    CHECK(expectedLeak == 534);
    CHECK(waveDef(0).count == 0);
    CHECK(waveDef(21).count == 0);
    CHECK(waveBonus(0) == 0 && waveBonus(21) == 0);
    CHECK(towerSpec(TowerKind::Ballista).cost == 70);
    CHECK(towerSpec(TowerKind::Mortar).cost == 110);
    CHECK(towerSpec(TowerKind::Frost).cost == 90);
    CHECK(towerSpec(TowerKind::Arc).cost == 140);
    CHECK(enemySpec(EnemyKind::Grunt).hp == 70);
    CHECK(enemySpec(EnemyKind::Runner).hp == 45);
    CHECK(enemySpec(EnemyKind::Brute).hp == 250);
    CHECK(enemySpec(EnemyKind::Boss).hp == 3000);
  }

  // ------------------------------------------------------ spawn schedule
  beginTest("spawn schedule is complete and sorted");
  {
    Game g;
    g.wave = 2;
    CHECK(g.startWave());
    CHECK(g.wave == 3);
    CHECK(g.spawnQueue.size() == 9);
    g.credits = 100000;
    const int expectedTick[9] = {0, 15, 30, 40, 45, 54, 60, 68, 82};
    const EnemyKind expectedKind[9] = {
        EnemyKind::Grunt, EnemyKind::Grunt, EnemyKind::Grunt, EnemyKind::Runner,
        EnemyKind::Grunt, EnemyKind::Runner, EnemyKind::Grunt, EnemyKind::Runner,
        EnemyKind::Runner};
    for (int i = 0; i < 9; ++i) {
      CHECK(g.spawnQueue[static_cast<std::size_t>(i)].tick == expectedTick[i]);
      CHECK(g.spawnQueue[static_cast<std::size_t>(i)].kind == expectedKind[i]);
    }
    g.wave = 20;
    CHECK(g.phase == Phase::Wave);
  }

  // ------------------------------------------------------ build validation
  beginTest("build validation, reasons and no state change on refusal");
  {
    Game g;
    const char* why = "unset";
    CHECK(g.buildTower(3, 3, TowerKind::Ballista, &why));
    CHECK(why[0] == '\0');
    CHECK(g.credits == 170);
    CHECK(g.towers.size() == 1);
    CHECK(g.towerIdAt(3, 3) == 1);
    CHECK(g.towerIdAt(4, 3) == 0);
    CHECK(g.cellOccupied(3, 3) && !g.cellOccupied(4, 3));
    CHECK(g.isCellBuildable(4, 3) && !g.isCellBuildable(2, 2));

    CHECK(!g.buildTower(3, 3, TowerKind::Mortar, &why));
    CHECK(reasonIs(why, "occupied"));
    CHECK(g.credits == 170);
    CHECK(g.towers.size() == 1);

    CHECK(!g.buildTower(2, 2, TowerKind::Ballista, &why));
    CHECK(reasonIs(why, "path_cell"));

    CHECK(!g.buildTower(-1, 0, TowerKind::Ballista, &why));
    CHECK(reasonIs(why, "invalid_cell"));
    CHECK(!g.buildTower(16, 0, TowerKind::Ballista, &why));
    CHECK(reasonIs(why, "invalid_cell"));
    CHECK(!g.buildTower(0, 10, TowerKind::Ballista, &why));
    CHECK(reasonIs(why, "invalid_cell"));

    g.credits = 69;
    CHECK(!g.buildTower(4, 3, TowerKind::Ballista, &why));
    CHECK(reasonIs(why, "insufficient_funds"));
    CHECK(g.credits == 69);
    CHECK(g.towers.size() == 1);

    CHECK(!g.buildTower(4, 3, static_cast<TowerKind>(99), &why));
    CHECK(reasonIs(why, "invalid_kind"));
    CHECK(g.credits == 69);
    CHECK(g.towers.size() == 1);

    g.credits = 110;
    CHECK(g.buildTower(0, 0, TowerKind::Mortar, &why));
    CHECK(g.credits == 0);
    CHECK(g.towers.size() == 2);
    CHECK(g.towers[1].spent == 110 && g.towers[1].kind == TowerKind::Mortar);
  }

  // ----------------------------------------------------------- upgrade
  beginTest("upgrade costs, level bounds and spent tracking");
  {
    Game g;
    g.credits = 1000;
    CHECK(g.buildTower(3, 3, TowerKind::Ballista));
    CHECK(g.credits == 930);
    Tower* t = &g.towers[0];
    CHECK(t->level == 1);
    CHECK(g.upgradeCost(*t) == 60);
    CHECK(g.upgradeTower(t->id));
    CHECK(t->level == 2);
    CHECK(t->spent == 130);
    CHECK(g.credits == 870);
    CHECK(g.upgradeCost(*t) == 95);
    CHECK(g.upgradeTower(t->id));
    CHECK(t->level == 3);
    CHECK(t->spent == 225);
    CHECK(g.credits == 775);
    CHECK(g.upgradeCost(*t) == 0);
    const char* why = "unset";
    CHECK(!g.upgradeTower(t->id, &why));
    CHECK(reasonIs(why, "max_level"));
    CHECK(g.upgradeTower(999, &why) == false);
    CHECK(reasonIs(why, "no_tower"));

    g.credits = 1000;
    CHECK(g.buildTower(4, 3, TowerKind::Mortar));
    const int mortarId = g.towers.back().id;
    CHECK(g.towers.back().level == 1);
    g.credits = 89;
    CHECK(!g.upgradeTower(mortarId, &why));
    CHECK(reasonIs(why, "insufficient_funds"));
    CHECK(g.credits == 89);
    g.credits = 90;
    CHECK(g.upgradeTower(mortarId));
    CHECK(g.towers.back().level == 2);
    CHECK(g.credits == 0);
    g.phase = Phase::Defeat;
    CHECK(!g.upgradeTower(mortarId, &why));
    CHECK(reasonIs(why, "game_over"));
  }

  // --------------------------------------------------------------- sell
  beginTest("sell refund, removal and mode/upgrade behaviour");
  {
    Game g;
    g.credits = 1000;
    CHECK(g.buildTower(3, 3, TowerKind::Ballista));
    const int id = g.towers[0].id;
    CHECK(g.upgradeTower(id));
    CHECK(g.upgradeTower(id));
    CHECK(g.towers[0].spent == 225);
    CHECK(g.sellValue(g.towers[0]) == 157);
    CHECK(g.credits == 775);
    CHECK(g.sellTower(id));
    CHECK(g.credits == 932);
    CHECK(g.towers.empty());
    const char* why = "unset";
    CHECK(!g.sellTower(id, &why));
    CHECK(reasonIs(why, "no_tower"));

    CHECK(g.buildTower(3, 3, TowerKind::Ballista));
    openTestWave(g);
    CHECK(g.sellTower(g.towers[0].id));
    CHECK(g.towers.empty());

    g.phase = Phase::Defeat;
    CHECK(!g.sellTower(1, &why));
    CHECK(reasonIs(why, "game_over"));
    CHECK(!g.cycleTarget(1, &why));
    CHECK(reasonIs(why, "game_over"));
  }

  // ---------------------------------------------------- target selection
  beginTest("target modes, range and deterministic tie-breaks");
  {
    Game g;
    const int tid = addTower(g, 3, 1, TowerKind::Ballista);
    openTestWave(g);
    const int a = g.spawnEnemyForTest(EnemyKind::Grunt, 5000);
    const int b = g.spawnEnemyForTest(EnemyKind::Grunt, 7500);
    const int c = g.spawnEnemyForTest(EnemyKind::Grunt, 7500);
    CHECK(a == 1 && b == 2 && c == 3);
    CHECK(g.enemies.size() == 3);

    const int ti = g.towerIndexById(tid);
    CHECK(ti == 0);
    const Tower& tower = g.towers[0];

    int picked = g.pickTarget(tower, TargetMode::First);
    CHECK(picked >= 0);
    CHECK(picked >= 0 && g.enemies[static_cast<std::size_t>(picked)].id == b);

    picked = g.pickTarget(tower, TargetMode::Nearest);
    CHECK(picked >= 0 && g.enemies[static_cast<std::size_t>(picked)].id == a);

    g.enemies[static_cast<std::size_t>(g.enemyIndexById(b))].hp = 30;
    g.enemies[static_cast<std::size_t>(g.enemyIndexById(c))].hp = 30;
    picked = g.pickTarget(tower, TargetMode::Strongest);
    CHECK(picked >= 0 && g.enemies[static_cast<std::size_t>(picked)].id == a);

    g.enemies[static_cast<std::size_t>(g.enemyIndexById(a))].hp = 70;
    g.enemies[static_cast<std::size_t>(g.enemyIndexById(b))].hp = 70;
    g.enemies[static_cast<std::size_t>(g.enemyIndexById(c))].hp = 70;
    picked = g.pickTarget(tower, TargetMode::First);
    CHECK(picked >= 0 && g.enemies[static_cast<std::size_t>(picked)].id == b);
    CHECK(g.enemies[static_cast<std::size_t>(g.enemyIndexById(b))].pathDist ==
          g.enemies[static_cast<std::size_t>(g.enemyIndexById(c))].pathDist);

    // A fourth enemy far along the path but well outside the 3000 range.
    const int far = g.spawnEnemyForTest(EnemyKind::Grunt, 12500);
    picked = g.pickTarget(tower, TargetMode::First);
    CHECK(picked >= 0 && g.enemies[static_cast<std::size_t>(picked)].id != far);

    g.cycleTarget(tid);
    CHECK(g.towers[0].mode == TargetMode::Strongest);
    g.cycleTarget(tid);
    CHECK(g.towers[0].mode == TargetMode::Nearest);
    g.cycleTarget(tid);
    CHECK(g.towers[0].mode == TargetMode::First);
  }

  // ------------------------------------------------------------ ballista
  beginTest("ballista bolt flight, damage and target tracking");
  {
    Game g;
    addTower(g, 3, 1, TowerKind::Ballista);
    openTestWave(g);
    const int e = g.spawnEnemyForTest(EnemyKind::Grunt, 6500);
    g.step();
    CHECK(g.enemies.size() == 1);
    CHECK(g.projectiles.size() == 1);
    CHECK(g.projectiles[0].homing);
    CHECK(g.projectiles[0].targetId == e);
    CHECK(g.projectiles[0].timer == 2);
    CHECK(g.enemies[0].hp == 70);
    g.step();
    CHECK(g.enemies[0].hp == 70);
    CHECK(g.projectiles.size() == 1);
    g.step();
    CHECK(g.enemies[0].hp == 48);
    CHECK(g.totalKills == 0);
    CHECK(g.projectiles.empty());

    // Armor is applied to physical damage; 22-6 = 16 against a Brute.
    Game h;
    addTower(h, 3, 1, TowerKind::Ballista);
    openTestWave(h);
    h.spawnEnemyForTest(EnemyKind::Brute, 6500);
    h.stepN(3);
    CHECK(h.enemies.size() == 1);
    CHECK(h.enemies[0].hp == 234);
    CHECK(h.enemies[0].maxHp == 250);

    // Killing shots pay bounty once and remove the enemy.
    Game k;
    addTower(k, 3, 1, TowerKind::Ballista);
    openTestWave(k);
    k.credits = 1000;
    const int target = k.spawnEnemyForTest(EnemyKind::Grunt, 6500);
    k.enemies[0].hp = 10;
    k.stepN(3);
    CHECK(k.enemies.empty());
    CHECK(k.totalKills == 1);
    CHECK(k.credits == 1012);
    (void)target;
    CHECK(k.towerIndexById(1) == 0);
  }

  // ------------------------------------------------------- armor helper
  beginTest("physical armor table and minimum damage");
  {
    CHECK(damageAfterArmor(22, EnemyKind::Grunt) == 22);
    CHECK(damageAfterArmor(22, EnemyKind::Runner) == 22);
    CHECK(damageAfterArmor(22, EnemyKind::Brute) == 16);
    CHECK(damageAfterArmor(22, EnemyKind::Boss) == 12);
    CHECK(damageAfterArmor(100, EnemyKind::Boss) == 90);
    CHECK(damageAfterArmor(6, EnemyKind::Brute) == 1);
    CHECK(damageAfterArmor(6, EnemyKind::Boss) == 1);
    CHECK(damageAfterArmor(1, EnemyKind::Brute) == 1);
    CHECK(enemySpec(EnemyKind::Boss).armor == 10);
    CHECK(enemySpec(EnemyKind::Brute).armor == 6);
    CHECK(enemySpec(EnemyKind::Grunt).armor == 0);
  }

  // -------------------------------------------------------------- mortar
  beginTest("mortar delayed splash with the intended footprint");
  {
    Game g;
    addTower(g, 3, 1, TowerKind::Mortar);
    openTestWave(g);
    const int g1 = g.spawnEnemyForTest(EnemyKind::Grunt, 7500);
    const int g2 = g.spawnEnemyForTest(EnemyKind::Grunt, 6500);
    const int g3 = g.spawnEnemyForTest(EnemyKind::Grunt, 5000);
    g.step();
    CHECK(g.projectiles.size() == 1);
    CHECK(!g.projectiles[0].homing);
    CHECK(g.projectiles[0].timer == 13);
    CHECK(g.projectiles[0].splash == 1300);
    CHECK(enemyById(g, g1)->hp == 70);
    CHECK(enemyById(g, g2)->hp == 70);
    CHECK(enemyById(g, g3)->hp == 70);
    g.stepN(12);
    CHECK(g.projectiles.size() == 1);
    CHECK(enemyById(g, g1)->hp == 70);
    g.step();
    CHECK(g.projectiles.empty());
    CHECK(enemyById(g, g1)->hp == 30);
    CHECK(enemyById(g, g2)->hp == 30);
    CHECK(enemyById(g, g3)->hp == 70);
  }

  // --------------------------------------------------------------- frost
  beginTest("frost pulse, slow duration and boss slow resistance");
  {
    Game g;
    const int tid = addTower(g, 3, 3, TowerKind::Frost);
    openTestWave(g);
    const int e = g.spawnEnemyForTest(EnemyKind::Grunt, 6500);
    g.step();
    CHECK(enemyById(g, e)->hp == 64);
    CHECK(enemyById(g, e)->slowPct == 30);
    CHECK(enemyById(g, e)->slowTicks == 36);
    CHECK(g.sellTower(tid));
    g.step();
    CHECK(enemyById(g, e)->pathDist == 6560 + 42);
    CHECK(enemyById(g, e)->slowTicks == 35);
    g.stepN(35);
    CHECK(enemyById(g, e)->slowPct == 0);
    CHECK(enemyById(g, e)->slowTicks == 0);

    Game h;
    addTower(h, 3, 3, TowerKind::Frost);
    openTestWave(h);
    const int boss = h.spawnEnemyForTest(EnemyKind::Boss, 6500);
    h.step();
    CHECK(enemyById(h, boss)->hp == 2999);
    CHECK(enemyById(h, boss)->slowPct == 15);
    CHECK(enemyById(h, boss)->slowTicks == 36);
  }

  // ----------------------------------------------------------------- arc
  beginTest("arc chain, falloff and armor-ignoring damage");
  {
    Game g;
    addTower(g, 3, 3, TowerKind::Arc);
    openTestWave(g);
    const int a = g.spawnEnemyForTest(EnemyKind::Brute, 6500);
    const int b = g.spawnEnemyForTest(EnemyKind::Brute, 7000);
    const int c = g.spawnEnemyForTest(EnemyKind::Brute, 7500);
    g.step();
    CHECK(enemyById(g, c)->hp == 230);
    CHECK(enemyById(g, b)->hp == 238);
    CHECK(enemyById(g, a)->hp == 243);
    CHECK(g.projectiles.empty());
    CHECK(g.totalKills == 0);

    Game h;
    addTower(h, 3, 3, TowerKind::Arc);
    openTestWave(h);
    const int target = h.spawnEnemyForTest(EnemyKind::Grunt, 7000);
    h.enemies[0].hp = 12;
    const int creditsBefore = h.credits;
    h.step();
    CHECK(h.enemies.empty());
    CHECK(h.totalKills == 1);
    CHECK(h.credits == creditsBefore + 12);
    (void)target;
  }

  // ------------------------------------------------------------- cadence
  beginTest("tower cooldown cadence, upgrade preservation and projectile lock");
  {
    Game g;
    addTower(g, 3, 1, TowerKind::Ballista);
    openTestWave(g);
    const int boss = g.spawnEnemyForTest(EnemyKind::Boss, 7500);
    g.step();
    CHECK(g.towers[0].lastFireTick == 1);
    CHECK(g.towers[0].cooldown == 11);
    CHECK(g.projectiles.size() == 1);

    // Upgrading preserves the cooldown and does not retroactively buff a bolt
    // that is already in flight.
    CHECK(g.upgradeTower(g.towers[0].id));
    CHECK(g.towers[0].level == 2);
    CHECK(g.towers[0].cooldown == 11);
    g.stepN(2);
    CHECK(g.towers[0].lastFireTick == 1);
    CHECK(g.towers[0].cooldown == 9);
    CHECK(g.enemies[0].hp == 2988);
    g.stepN(8);
    CHECK(g.towers[0].lastFireTick == 1);
    g.step();
    CHECK(g.towers[0].lastFireTick == 12);
    CHECK(g.projectiles.size() == 1);
    CHECK(enemyById(g, boss)->hp == 2988);
  }

  // ------------------------------------------------------ leaks / defeat
  beginTest("leaks, defeat and command lock after game over");
  {
    Game g;
    openTestWave(g);
    g.lives = 1;
    g.spawnEnemyForTest(EnemyKind::Grunt, 28900);
    g.stepN(5);
    CHECK(g.phase == Phase::Defeat);
    CHECK(g.lives == 0);
    CHECK(g.totalLeaks == 1);
    CHECK(g.enemies.empty());
    const char* why = "unset";
    CHECK(!g.buildTower(3, 3, TowerKind::Ballista, &why));
    CHECK(reasonIs(why, "game_over"));
    CHECK(!g.startWave(&why));
    CHECK(reasonIs(why, "game_over"));
    CHECK(!g.upgradeTower(1, &why));
    CHECK(reasonIs(why, "game_over"));
  }

  // ------------------------------------------------------- wave 1 tower run
  beginTest("wave 1 is clearable by three ballistas with expected economy");
  {
    Game g;
    CHECK(g.buildTower(3, 3, TowerKind::Ballista));
    CHECK(g.buildTower(6, 4, TowerKind::Ballista));
    CHECK(g.buildTower(8, 5, TowerKind::Ballista));
    CHECK(g.credits == 30);
    CHECK(g.startWave());
    CHECK(g.wave == 1);
    CHECK(g.spawnQueue.size() == 4);
    runWaveToEnd(g);
    CHECK(g.phase == Phase::Build);
    CHECK(g.wavesCleared == 1);
    CHECK(g.lives == 20);
    CHECK(g.totalKills == 4);
    CHECK(g.totalLeaks == 0);
    CHECK(g.enemies.empty());
    CHECK(g.credits == 107);
    CHECK(g.projectiles.empty());
  }

  // ------------------------------------------------------- start guards
  beginTest("start-wave guards and victory state");
  {
    Game g;
    CHECK(g.startWave());
    CHECK(g.phase == Phase::Wave);
    const char* why = "unset";
    CHECK(!g.startWave(&why));
    CHECK(reasonIs(why, "wrong_phase"));

    Game h;
    h.wave = 20;
    CHECK(!h.startWave(&why));
    CHECK(reasonIs(why, "all_waves_done"));

    Game k;
    k.phase = Phase::Victory;
    CHECK(!k.startWave(&why));
    CHECK(reasonIs(why, "game_over"));

    Game m;
    m.wave = 19;
    m.lives = 100;
    CHECK(m.startWave());
    CHECK(m.wave == 20);
    CHECK(m.spawnQueue.size() == 36);
  }

  // --------------------------------------------------- full no-tower run
  beginTest("all 20 waves flow without towers; total leaks and bonuses");
  {
    Game g;
    g.lives = 100000;
    int guard = 0;
    while (g.phase != Phase::Victory && g.phase != Phase::Defeat && guard < 20) {
      CHECK(g.startWave());
      runWaveToEnd(g);
      ++guard;
    }
    CHECK(guard == 20);
    CHECK(g.phase == Phase::Victory);
    CHECK(g.wavesCleared == 20);
    CHECK(g.wave == 20);
    CHECK(g.totalKills == 0);
    CHECK(g.totalLeaks == 414);
    CHECK(g.lives == 100000 - 534);
    CHECK(g.credits == kStartCredits + 1340);
    CHECK(g.enemies.empty() && g.projectiles.empty());
    CHECK(g.spawnQueue.empty());
  }

  // ------------------------------------------------------- final-wave win
  beginTest("wave 20 victory, leak cost and final bonus");
  {
    Game g;
    g.wave = 19;
    g.wavesCleared = 19;
    g.lives = 100;
    CHECK(g.startWave());
    CHECK(g.wave == 20);
    runWaveToEnd(g);
    CHECK(g.phase == Phase::Victory);
    CHECK(g.wavesCleared == 20);
    CHECK(g.totalLeaks == 36);
    CHECK(g.lives == 38);
    CHECK(g.credits == kStartCredits + 105);
  }

  // ------------------------------------------------------ determinism
  beginTest("state hash reproducibility, divergence and reset");
  {
    Game a;
    Game b;
    const std::uint64_t initial = a.hash();
    CHECK(initial == b.hash());
    CHECK(a.buildTower(3, 3, TowerKind::Ballista));
    CHECK(b.buildTower(3, 3, TowerKind::Ballista));
    CHECK(a.startWave() && b.startWave());
    for (int i = 0; i < 100; ++i) {
      a.step();
      b.step();
      if (i % 10 == 0) CHECK(a.hash() == b.hash());
    }
    CHECK(a.hash() == b.hash());
    CHECK(a.tick == 100 && b.tick == 100);
    CHECK(a.credits == b.credits);
    CHECK(a.lives == b.lives);

    a.reset();
    CHECK(a.hash() == initial);
    CHECK(a.credits == kStartCredits && a.wave == 0);
    CHECK(a.towers.empty() && a.enemies.empty());

    b.credits -= 1;
    CHECK(a.hash() != b.hash());
  }

  std::printf("\nRESULT: %d passed, %d failed, %d total\n", gPass, gFail, gPass + gFail);
  std::printf("GROUPS: %d\n", gTest);
  return gFail == 0 ? 0 : 1;
}
