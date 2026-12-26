#include <array>
#include <cstring>
#include <utility>

#include "Arcomage/Arcomage.h"

#include "Engine/Data/HouseEnumFunctions.h"
#include "Engine/GameType.h"
#include "Engine/Party.h"
#include "Engine/Tables/HouseTable.h"

#include "GUI/UI/UIHouses.h"

#include "Testing/Game/GameTest.h"

// The card table's state lives at file scope in Arcomage.cpp.
extern std::array<ArcomagePlayer, 2> am_Players;
extern int max_tower_height, max_resources_amount, opponent_mastery;
extern int current_player_num, current_card_slot_index;
extern char playdiscard_anim_start, drawn_card_anim_start;

// Gives up a running game or dismisses a finished one, then walks out of the tavern.
static void leaveCardTable(EngineController &game) {
    if (pArcomageGame->_gameInProgress && !pArcomageGame->_gameOver) {
        game.pressAndReleaseKey(PlatformKey::KEY_ESCAPE);  // asks to confirm
        game.tick(1);
        game.pressAndReleaseKey(PlatformKey::KEY_ESCAPE);
        game.tick(2);
    }
    for (int i = 0; i < 100 && pArcomageGame->_gameInProgress; i++) {
        game.pressAndReleaseKey(PlatformKey::KEY_SPACE);
        game.tick(2);
    }
    for (int i = 0; i < 10 && window_SpeakInHouse; i++) {
        game.pressAndReleaseKey(PlatformKey::KEY_ESCAPE);
        game.tick(2);
    }
    ASSERT_FALSE(pArcomageGame->_gameInProgress);
}

// Walks into the tavern as its door's event does and takes a seat at the card table, up to the party's first turn.
static void openCardTable(EngineController &game, HouseId tavern) {
    ASSERT_FALSE(pArcomageGame->_gameInProgress);
    game.runGameRoutine([&] {
        if (enterHouse(tavern))
            createHouseUI(tavern);
    });
    game.tick(2);
    ASSERT_TRUE(window_SpeakInHouse);
    if (currentHouseNpc == -1) {  // a tavern with a resident opens on the portraits
        for (int i = 0; i < std::ssize(houseNpcs); i++) {
            if (houseNpcs[i].type == HOUSE_PROPRIETOR) {
                game.runGameRoutine([&] { updateHouseNPCTopics(i); });
                game.tick(2);
                break;
            }
        }
    }
    selectProprietorDialogueOption(DIALOGUE_TAVERN_ARCOMAGE_MAIN);
    game.tick(2);
    selectProprietorDialogueOption(DIALOGUE_TAVERN_ARCOMAGE_RESULT);
    for (int i = 0; i < 100 && !pArcomageGame->_gameInProgress; i++)
        game.tick(1);
    ASSERT_TRUE(pArcomageGame->_gameInProgress);

    // The deal is animated, and the table takes no move until it has been still for a few frames.
    for (int i = 0, steady = 0; i < 1000 && steady < 5; i++) {
        game.tick(1);
        steady = current_player_num == 0 && !drawn_card_anim_start && !playdiscard_anim_start ? steady + 1 : 0;
    }
    ASSERT_EQ(current_player_num, 0);
}

static int cardId(const char *name) {
    for (int i = 0; i < 87; i++)
        if (std::strcmp(pCards[i].pCardName, name) == 0)
            return i;
    return -1;
}

// Ends the turn with a key on the first card in hand, then waits for the judgement and leaves the table.
static void finishGame(EngineController &game, PlatformKey key) {
    for (int i = 0; i < 10 && current_card_slot_index != 0; i++) {  // the mouse may rest on another card
        game.pressAndReleaseKey(PlatformKey::KEY_RIGHT);
        game.tick(1);
    }
    ASSERT_EQ(current_card_slot_index, 0);
    game.pressAndReleaseKey(key);
    for (int i = 0; i < 1000 && !pArcomageGame->_gameOver; i++)
        game.tick(1);
    ASSERT_TRUE(pArcomageGame->_gameOver);
    game.tick(1);
    game.pressAndReleaseKey(PlatformKey::KEY_SPACE);
    for (int i = 0; i < 100 && pArcomageGame->_gameInProgress; i++)
        game.tick(1);
    ASSERT_FALSE(pArcomageGame->_gameInProgress);
}

GAME_TEST(MM8, Arcomage_TavernConditions) {
    // Each of the eleven taverns deals the original's row of mm8.exe's table at 0x4F2D60, which 0x40A76E indexes
    // by house id minus 107.
    REQUIRE_MM8();

    struct Row {
        int maxTower, maxResources, tower, wall, quarry, magic, zoo, bricks, gems, beasts, mastery;
        bool operator==(const Row &) const = default;
    };
    static constexpr std::array<Row, 11> kRows = {{
        {30, 100, 15, 5, 2, 2, 2, 10, 10, 10, 0},
        {50, 150, 20, 5, 2, 2, 2, 5, 5, 5, 1},
        {50, 150, 20, 5, 2, 2, 2, 5, 5, 5, 2},
        {75, 200, 25, 10, 3, 3, 3, 5, 5, 5, 2},
        {75, 200, 20, 10, 3, 3, 3, 5, 5, 5, 1},
        {100, 300, 30, 15, 4, 4, 4, 10, 10, 10, 1},
        {100, 300, 30, 15, 4, 4, 4, 10, 10, 10, 2},
        {150, 400, 20, 10, 5, 5, 5, 25, 25, 25, 0},
        {200, 500, 20, 10, 1, 1, 1, 15, 15, 15, 2},
        {100, 300, 20, 50, 1, 1, 5, 5, 5, 25, 0},
        {125, 350, 10, 20, 3, 1, 2, 15, 5, 10, 2},
    }};

    for (int i = 0; i < 11; i++) {
        HouseId tavern = static_cast<HouseId>(107 + i);
        SCOPED_TRACE(std::to_underlying(tavern));
        ASSERT_NO_FATAL_FAILURE(leaveCardTable(game));  // a table an earlier test left open
        game.startNewGame();
        ASSERT_NO_FATAL_FAILURE(openCardTable(game, tavern));

        const ArcomagePlayer &enemy = am_Players[1];  // has had no turn yet, so it still holds the start values
        Row row = {max_tower_height, max_resources_amount, enemy.tower_height, enemy.wall_height,
                   enemy.quarry_level + 1, enemy.magic_level + 1, enemy.zoo_level + 1,  // shown with the bonus level
                   enemy.resource_bricks, enemy.resource_gems, enemy.resource_beasts, opponent_mastery};
        EXPECT_EQ(row, kRows[i]);

        ASSERT_NO_FATAL_FAILURE(leaveCardTable(game));
    }
}

GAME_TEST(MM8, Arcomage_BothTowersBuiltTallerWallWins) {
    // One card finishing both towers at the same height was judged a draw whatever the walls.
    REQUIRE_MM8();

    for (bool ourWallTaller : {true, false}) {
        SCOPED_TRACE(ourWallTaller);
        auto goldTape = tapes.gold();
        ASSERT_NO_FATAL_FAILURE(leaveCardTable(game));
        game.startNewGame();
        test.startTaping();
        HouseId tavern = static_cast<HouseId>(107);
        ASSERT_NO_FATAL_FAILURE(openCardTable(game, tavern));

        int matrix = cardId("Crystal Matrix");  // our tower +3, the enemy's +1
        ASSERT_NE(matrix, -1);
        am_Players[0].cards_at_hand[0] = matrix;
        for (ArcomagePlayer &player : am_Players)  // no resources left over to settle a draw
            player.resource_bricks = player.resource_gems = player.resource_beasts = 0;
        am_Players[0].resource_gems = pCards[matrix].needed_gems;
        am_Players[0].tower_height = max_tower_height - 3;
        am_Players[1].tower_height = max_tower_height - 1;
        am_Players[0].wall_height = ourWallTaller ? 10 : 5;
        am_Players[1].wall_height = ourWallTaller ? 5 : 10;
        ASSERT_NO_FATAL_FAILURE(finishGame(game, PlatformKey::KEY_SPACE));
        test.stopTaping();

        EXPECT_EQ(am_Players[0].tower_height, am_Players[1].tower_height);
        EXPECT_EQ(pArcomageGame->_gameWinner, ourWallTaller ? 1 : 2);
        EXPECT_EQ(goldTape.delta(), ourWallTaller ? static_cast<int>(houseTable[tavern].fPriceMultiplier * 100) : 0);
    }
}

GAME_TEST(MM8, Arcomage_TiedGemsAndBeastsReachTheGoal) {
    // A player tied for the most gems and beasts was judged by the bricks, and lost a finished game.
    REQUIRE_MM8();

    auto goldTape = tapes.gold();
    ASSERT_NO_FATAL_FAILURE(leaveCardTable(game));
    game.startNewGame();
    test.startTaping();
    HouseId tavern = static_cast<HouseId>(107);
    ASSERT_NO_FATAL_FAILURE(openCardTable(game, tavern));

    am_Players[0].resource_bricks = 0;
    am_Players[0].cards_at_hand[0] = cardId("Amethyst");  // a card that may be discarded
    am_Players[0].resource_gems = max_resources_amount;
    am_Players[0].resource_beasts = max_resources_amount;
    ASSERT_NO_FATAL_FAILURE(finishGame(game, PlatformKey::KEY_CONTROL));
    test.stopTaping();

    EXPECT_EQ(pArcomageGame->_gameWinner, 1);
    EXPECT_EQ(goldTape.delta(), static_cast<int>(houseTable[tavern].fPriceMultiplier * 100));
    EXPECT_TRUE(pParty->pArcomageWins[arcomageTavernIndex(tavern)]);
}
