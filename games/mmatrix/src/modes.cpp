// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TimeLincoln. Part of cps2recomp.
//
// Mars Matrix: the menu's "Alternative modes" and training mode (the toolkit's shmup/shmup.h): what they need of the game.
//
// A mode gets into a game the way a player does: a credit, Start, Start again to skip the lesson, and the stage begins
// (the manager at 06). There is no choice of fighter: player 1 flies the Mosquito 01. The stage it begins at is put in
// where a game's start sets it (game.cpp).
#include "mmatrix.h"
#include "shmup.h"
#include "state.h"

#include <cstdio>
#include <string>

namespace cps2recomp {

namespace {
    using namespace mmatrix;

    // The boss's clock was made this many frames ago (the boss's code calls 1603EA every frame or two while it is
    // fought; after its end, never): a watch counts it. (Kept with the state.)
    constexpr int32_t kBossGone = 8;
    struct Boss {
        int32_t since = kBossGone;
    } g_boss;

    bool BossClock(M68K &) {
        g_boss.since = 0;
        return false;
    }

    bool Playing() {
        return Ram16(kMode) == kModePlay;
    }

    bool BossOn() {
        return Playing() && g_boss.since < kBossGone;
    }

    bool ToPlay(Machine &machine, const shmup::Begin &, int32_t frames) {
        const uint16_t mode = Ram16(kMode);
        if (mode == kModePlay) {
            return true;
        }
        if (mode == kModeBegin) {
            machine.players[0] = (frames & 4) ? kStart : 0; // (Start skips the lesson)
        }
        return false;
    }

    void ShipBoxes(std::vector<HudBox> &boxes) {
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t ship = Ram32(Player(n) + kPlayerShip);
            if (ship < 0xFF0000) {
                continue;
            }
            // (the game counts heights up from the picture's foot, as Giga Wing does: the box's bottom is 4 below the
            // place, its top 4 above, and the picture's rows count down from its top)
            const int x = static_cast<int16_t>(Ram16(ship + kShipX)) - kShipBoxLeft,
                      y = Video::kHeight - (static_cast<int16_t>(Ram16(ship + kShipY)) - kShipBoxUp + kShipBoxHeight);
            // (bright green in a black edge, to stand out from any ship)
            boxes.push_back({x - 1, y - 1, kShipBoxWidth + 2, kShipBoxHeight + 2, 0, 0, 0, 255});
            boxes.push_back({x, y, kShipBoxWidth, kShipBoxHeight, 0, 255, 0, 255});
        }
    }

    void Readout(int player, std::vector<std::string> &lines) {
        const uint16_t exp = Ram16(Player(player) + kPlayerExp);
        char text[16];
        std::snprintf(text, sizeof text, "%X", exp);
        lines.push_back(std::string("Experience ") + text);
        if (BossOn()) {
            std::snprintf(text, sizeof text, "%X", Ram16(kBossSeconds));
            lines.push_back(std::string("Boss ") + text + " s");
        }
    }
} // namespace

// Whether the player's own choices (free play, the cheats, where a game starts, the board's continue) are left out now
bool ChoicesLeftOut() {
    return shmup::AnyMode();
}
bool ScoreModeOn() {
    return shmup::NoContinue();
}

void ModesBeforeFrame(Machine &machine) {
    shmup::BeforeFrame(machine);
}
void ModesFrame(Machine &machine) {
    if (g_boss.since < kBossGone) {
        g_boss.since++;
    }
    shmup::Frame(machine);
}
void ModesState(Archive &ar) {
    shmup::State(ar);
    ar.Pod(g_boss);
}

void RegisterModes() {
    shmup::Description d;
    d.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6"};
    d.fighters = {"Mosquito 01"};
    d.canStart = [](const Machine &) { return Ram16(kMode) == kModeShow; };
    d.credit = [] { SetRam16(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram16(kCredits)); };
    d.toPlay = ToPlay;
    d.inGame = [] {
        const uint16_t mode = Ram16(kMode);
        return mode == kModeBegin || mode == kModePlay || mode == kModeBetween;
    };
    d.playing = Playing;
    d.stage = [] { return static_cast<int>(Ram16(kStage)); };
    d.bossOn = BossOn;
    d.score = [](int player) { return Score(player); };
    d.setShips = [](int player, int ships) { SetRam16(Player(player) + kPlayerShips, static_cast<uint16_t>(ships)); };
    d.maxShips = 9;
    d.ships = [](int player) { return static_cast<int>(Ram16(Player(player) + kPlayerShips)); };
    d.shipBoxes = ShipBoxes;
    d.readout = Readout;
    d.readoutWords = "Each player's experience (EXP: the shot's level follows it) and the boss's clock.";
    d.summaryWords = "the score gained";
    d.showBegun = [](const Machine &) { return Ram16(kMode) == kModeShow; };
    shmup::Register(d);
    AddWatch(kBossClockCall, "BossClock", BossClock);
}

} // namespace cps2recomp
