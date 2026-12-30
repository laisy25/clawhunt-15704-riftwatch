// RIFTWATCH / 裂隙守望 -- deterministic scripted playthrough.
// Drives only the public player commands (build / upgrade / startWave / step)
// at a fixed 20 Hz. The plan below is a rule-level player, not a human
// playtest. Exit code 0 means a full 20-wave victory with lives remaining.
#include "rift_core.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace rift;

namespace {

struct Action {
  bool build = true;
  TowerKind kind = TowerKind::Ballista;
  int x = 0;
  int y = 0;
  int targetLevel = 0;
  bool done = false;
};

const Tower* towerAtCell(const Game& g, int x, int y) {
  const int id = g.towerIdAt(x, y);
  if (id == 0) return nullptr;
  const int idx = g.towerIndexById(id);
  return idx >= 0 ? &g.towers[static_cast<std::size_t>(idx)] : nullptr;
}

std::vector<Action> makePlan() {
  std::vector<Action> p;
  const auto build = [&p](TowerKind k, int x, int y) {
    Action a;
    a.build = true;
    a.kind = k;
    a.x = x;
    a.y = y;
    p.push_back(a);
  };
  const auto upgrade = [&p](int x, int y, int level) {
    Action a;
    a.build = false;
    a.x = x;
    a.y = y;
    a.targetLevel = level;
    p.push_back(a);
  };

  build(TowerKind::Ballista, 3, 3);
  build(TowerKind::Ballista, 6, 4);
  build(TowerKind::Ballista, 8, 5);
  build(TowerKind::Ballista, 12, 4);
  upgrade(3, 3, 2);
  upgrade(6, 4, 2);
  build(TowerKind::Ballista, 1, 3);
  upgrade(8, 5, 2);
  build(TowerKind::Mortar, 9, 8);
  build(TowerKind::Frost, 10, 6);
  upgrade(12, 4, 2);
  upgrade(3, 3, 3);
  upgrade(6, 4, 3);
  build(TowerKind::Arc, 5, 6);
  upgrade(8, 5, 3);
  upgrade(12, 4, 3);
  upgrade(1, 3, 2);
  build(TowerKind::Arc, 13, 3);
  upgrade(9, 8, 2);
  upgrade(10, 6, 2);
  build(TowerKind::Mortar, 6, 6);
  upgrade(1, 3, 3);
  upgrade(5, 6, 2);
  upgrade(13, 3, 2);
  upgrade(9, 8, 3);
  upgrade(10, 6, 3);
  upgrade(5, 6, 3);
  upgrade(13, 3, 3);
  upgrade(6, 6, 2);
  upgrade(6, 6, 3);
  return p;
}

bool buyOne(Game& g, std::vector<Action>& plan, std::vector<Action>& log) {
  for (Action& a : plan) {
    if (a.done) continue;

    if (a.build) {
      if (g.towerIdAt(a.x, a.y) != 0) {
        a.done = true;
        continue;
      }
      const TowerSpec& spec = towerSpec(a.kind);
      if (g.credits < spec.cost) return false;
      const char* why = "unset";
      if (!g.buildTower(a.x, a.y, a.kind, &why)) {
        std::printf("BUILD_REFUSED %s at %d,%d why=%s credits=%d\n",
                    spec.name, a.x, a.y, why, g.credits);
        return false;
      }
      a.done = true;
      log.push_back(a);
      return true;
    }

    const Tower* t = towerAtCell(g, a.x, a.y);
    if (t == nullptr) return false;
    if (t->level >= a.targetLevel) {
      a.done = true;
      continue;
    }
    const int cost = g.upgradeCost(*t);
    if (cost <= 0) {
      a.done = true;
      continue;
    }
    if (g.credits < cost) return false;
    const int id = t->id;
    const char* why = "unset";
    if (!g.upgradeTower(id, &why)) {
      std::printf("UPGRADE_REFUSED at %d,%d level=%d why=%s credits=%d\n",
                  a.x, a.y, a.targetLevel, why, g.credits);
      return false;
    }
    const Tower* after = towerAtCell(g, a.x, a.y);
    if (after != nullptr && after->level >= a.targetLevel) a.done = true;
    log.push_back(a);
    return true;
  }
  return false;
}

void buyAll(Game& g, std::vector<Action>& plan) {
  std::vector<Action> log;
  while (buyOne(g, plan, log)) {
  }
  for (const Action& a : log) {
    if (a.build) {
      std::printf("  buy %-8s at (%2d,%2d) -> credits=%d\n",
                  towerSpec(a.kind).name, a.x, a.y, g.credits);
    } else {
      std::printf("  up  (%2d,%2d) to L%d -> credits=%d\n", a.x, a.y,
                  a.targetLevel, g.credits);
    }
  }
}

}  // namespace

int main() {
  Game g;
  std::vector<Action> plan = makePlan();

  std::printf("RIFTWATCH scripted playthrough (build %s %s)\n", __DATE__, __TIME__);
  std::printf("start credits=%d lives=%d\n", g.credits, g.lives);
  buyAll(g, plan);

  for (int w = 1; w <= kTotalWaves; ++w) {
    const char* why = "unset";
    if (!g.startWave(&why)) {
      std::printf("START_REFUSED wave=%d why=%s phase=%d\n", w, why,
                  static_cast<int>(g.phase));
      return 2;
    }
    int steps = 0;
    while (g.phase == Phase::Wave && steps < 200000) {
      g.step();
      ++steps;
    }
    if (g.phase == Phase::Wave) {
      std::printf("TIMEOUT wave=%d tick=%d enemies=%d\n", w, g.tick,
                  g.liveEnemyCount());
      return 2;
    }
    std::printf("wave %2d done in %4d steps: lives=%2d credits=%5d kills=%3d "
                "leaks=%3d towers=%2d hash=%016llx\n",
                w, steps, g.lives, g.credits, g.totalKills, g.totalLeaks,
                static_cast<int>(g.towers.size()),
                static_cast<unsigned long long>(g.hash()));
    if (g.phase == Phase::Defeat) {
      std::printf("FINAL outcome=DEFEAT wave=%d tick=%d kills=%d leaks=%d\n", w,
                  g.tick, g.totalKills, g.totalLeaks);
      return 1;
    }
    if (g.phase == Phase::Build) buyAll(g, plan);
  }

  if (g.phase != Phase::Victory) {
    std::printf("FINAL unexpected phase=%d wave=%d\n", static_cast<int>(g.phase), g.wave);
    return 3;
  }
  std::printf("FINAL outcome=WON wave=%d tick=%d lives=%d credits=%d kills=%d "
              "leaks=%d towers=%d hash=%016llx\n",
              g.wave, g.tick, g.lives, g.credits, g.totalKills, g.totalLeaks,
              static_cast<int>(g.towers.size()),
              static_cast<unsigned long long>(g.hash()));
  return g.lives > 0 ? 0 : 4;
}
