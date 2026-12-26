#include <algorithm>
#include <ranges>

#include "GameTestCommon.h"

#include "Testing/Game/GameTest.h"

#include "Core/Time/Duration.h"

#include "Engine/Engine.h"
#include "Engine/Components/Control/EngineController.h"
#include "Engine/Evt/Processor.h"
#include "Engine/GameType.h"
#include "Engine/Graphics/Indoor.h"
#include "Engine/Graphics/Outdoor.h"
#include "Engine/MapEnums.h"
#include "Engine/Objects/Actor.h"
#include "Engine/Objects/ActorEnums.h"
#include "Engine/Objects/Chest.h"
#include "Engine/Party.h"
#include "Engine/Tables/MapTable.h"

static bool isLiving(const Actor &actor) {
    return actor.aiState != AIState::Dead && actor.aiState != AIState::Dying && actor.aiState != AIState::Removed &&
           actor.aiState != AIState::Disabled;
}

static int livingActors() {
    return static_cast<int>(std::ranges::count_if(pActors, isLiving));
}

static bool allChestsEmpty() {
    return std::ranges::all_of(vChests, [](const Chest &chest) { return std::ranges::empty(chest.inventory.entries()); });
}

// Leaves the map the way the game does, which autosaves it. A teleport through EngineController doesn't.
static void travel(EngineController &game, MapId map) {
    game.runGameRoutine([&] {
        onMapLeave();
        startMapTransition(MapDestination(map, MAP_START_POINT_PARTY));
    });
    game.tick();
    game.skipLoadingScreen();
}

static void killAllAndEmptyChests() {
    for (size_t i = 0; i < pActors.size(); i++)
        if (isLiving(pActors[i]))
            Actor::Die(static_cast<int>(i));
    for (Chest &chest : vChests)
        chest.inventory.clear();
}

// Puts the clock on the day that lies `days` after the day `lastRespawnDay`, as a map load counts days.
static void waitUntil(int lastRespawnDay, int days) {
    int wait = lastRespawnDay + days - (pParty->GetPlayingTime().toDays() + 1);
    pParty->GetPlayingTime() += Duration::fromDays(wait);
}

// A visited MM8 map never refilled: monsters stayed dead and chests stayed empty past the map's "Refil Days".
static void checkRefill(EngineController &game, MapId map, MapId elsewhere, LocationInfo *(*info)(), uint8_t *(*explored)()) {
    int interval = pMapTable->pInfos[map].respawnIntervalDays;
    ASSERT_GT(interval, 1);

    travel(game, map);
    ASSERT_GT(livingActors(), 0);
    ASSERT_FALSE(allChestsEmpty());
    int lastRespawnDay = info()->lastRespawnDay;
    int respawnCount = info()->respawnCount;
    killAllAndEmptyChests();
    info()->reputation = 5;
    *explored() = 1;
    engine->_persistentVariables.mapVars[74] = 7;

    travel(game, elsewhere);
    waitUntil(lastRespawnDay, interval - 1);
    travel(game, map);
    EXPECT_EQ(livingActors(), 0);
    EXPECT_TRUE(allChestsEmpty());
    EXPECT_EQ(engine->_persistentVariables.mapVars[74], 7);
    EXPECT_EQ(info()->lastRespawnDay, lastRespawnDay);

    travel(game, elsewhere);
    waitUntil(lastRespawnDay, interval);
    travel(game, map);
    EXPECT_GT(livingActors(), 0);
    EXPECT_FALSE(allChestsEmpty());
    EXPECT_EQ(engine->_persistentVariables.mapVars[74], 0);
    EXPECT_EQ(info()->lastRespawnDay, lastRespawnDay + interval);
    EXPECT_EQ(info()->respawnCount, respawnCount + 1);
    EXPECT_EQ(info()->reputation, 5);
    EXPECT_EQ(*explored(), 1);
}

GAME_TEST(MM8, Issue13321a_IndoorMapRefills) {
    REQUIRE_MM8();
    game.startNewGame();
    checkRefill(game, MAP_MM8_ABANDONED_TEMPLE, MAP_MM8_DAGGER_WOUND_ISLAND,
                [] { return &pIndoor->dlv; },
                [] { return reinterpret_cast<uint8_t *>(&pIndoor->_visible_outlines.back()); });
}

GAME_TEST(MM8, Issue13321b_OutdoorMapRefills) {
    REQUIRE_MM8();
    game.startNewGame();
    checkRefill(game, MAP_MM8_DAGGER_WOUND_ISLAND, MAP_MM8_ABANDONED_TEMPLE,
                [] { return &pOutdoor->ddm; },
                [] { return &pOutdoor->uFullyRevealedCellOnMap[0][0]; });
}

// Loading a save must not refill the map it was made on, however long ago the map was last refilled.
GAME_TEST(MM8, Issue13321c_LoadingSaveDoesNotRefill) {
    REQUIRE_MM8();
    game.startNewGame();
    for (MapId map : {MAP_MM8_ABANDONED_TEMPLE, MAP_MM8_DAGGER_WOUND_ISLAND}) {
        travel(game, map);
        ASSERT_GT(livingActors(), 0);
        killAllAndEmptyChests();
        const LocationInfo &info = map == MAP_MM8_ABANDONED_TEMPLE ? pIndoor->dlv : pOutdoor->ddm;
        int lastRespawnDay = info.lastRespawnDay;
        int respawnCount = info.respawnCount;
        waitUntil(lastRespawnDay, 2 * pMapTable->pInfos[map].respawnIntervalDays);

        // `loadGame` puts the saved monsters back over whatever the map load made, so their count alone proves nothing.
        game.loadGame(game.saveGame());
        EXPECT_EQ(info.lastRespawnDay, lastRespawnDay) << static_cast<int>(map);
        EXPECT_EQ(info.respawnCount, respawnCount) << static_cast<int>(map);
        EXPECT_EQ(livingActors(), 0) << static_cast<int>(map);
        EXPECT_TRUE(allChestsEmpty()) << static_cast<int>(map);
    }
}
