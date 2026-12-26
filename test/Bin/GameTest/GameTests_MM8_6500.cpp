#include <cstdlib>
#include <string>
#include <vector>

#include "GameTestCommon.h"

#include "Testing/Game/GameTest.h"

#include "Engine/Engine.h"
#include "Engine/Evt/Processor.h"
#include "Engine/Graphics/Image.h"
#include "Engine/Party.h"
#include "Engine/Tables/RosterTable.h"
#include "GUI/GUIEnums.h"
#include "GUI/GUIMessageQueue.h"
#include "GUI/GUIWindow.h"
#include "GUI/UI/UIBranchlessDialogue.h"
#include "GUI/UI/UIHouses.h"

// a new MM8 game leaves Devlin Arcanus (roster 1) and Elsbeth Lamentia (roster 7) on the Adventurer's
// Inn bench, and the Inn screen adds Devlin to the active party when his bench portrait is clicked.
GAME_TEST(Issues, Issue6808) {
    REQUIRE_MM8();
    game.startNewGame();
    game.tick(10);

    ASSERT_EQ(pParty->mm8Roster.innCount(), 2);
    ASSERT_TRUE(pParty->mm8Roster.isInInn(1));
    ASSERT_TRUE(pParty->mm8Roster.isInInn(7));

    bool entered = enterHouseThroughItsDoor(game, HouseId(185));
    ASSERT_TRUE(entered);
    game.tick(8);
    ASSERT_TRUE(window_SpeakInHouse);

    engine->_messageQueue->addMessageCurrentFrame(UIMSG_InnClickBenchPortrait, 1, 0);
    game.tick(2);
    EXPECT_TRUE(pParty->isRosterInParty(1));
    EXPECT_FALSE(pParty->mm8Roster.isInInn(1));
    EXPECT_TRUE(pParty->mm8Roster.isInInn(7));
    EXPECT_EQ(pParty->pCharacters[1].name, rosterMm8[1].name);
}

// Opening one of Escaton's riddles inside a house crashed the engine: closing the question cleared the house's
// dialogue window, and the next draw of the NPC options read it.
GAME_TEST(MM8, Issue12549) {
    REQUIRE_MM8();
    game.startNewGame();
    game.tick(10);

    std::vector<EventTrigger> riddles = engine->_globalEventMap.enumerateTriggers(EVENT_InputString);
    ASSERT_FALSE(riddles.empty());

    bool entered = enterHouseThroughItsDoor(game, HouseId(185));
    ASSERT_TRUE(entered);
    game.tick(8);
    ASSERT_TRUE(window_SpeakInHouse);
    ASSERT_EQ(current_screen_type, SCREEN_HOUSE);

    auto screenTape = tapes.screen();
    auto questionTape = tapes.custom([] { return pGUIWindow_BranchlessDialogue != nullptr; });
    auto dialogueWindowTape = tapes.custom([] { return pDialogueWindow != nullptr; });
    test.startTaping();
    game.runGameRoutine([&] { runEvent(EvtContext(EVT_SOURCE_GLOBAL, riddles[0].eventId), riddles[0].eventStep); });
    game.tick();
    game.pressAndReleaseKey(PlatformKey::KEY_ESCAPE);
    game.tick(2);
    EXPECT_EQ(screenTape, tape(SCREEN_BRANCHLESS_NPC_DIALOG, SCREEN_HOUSE));
    EXPECT_EQ(questionTape, tape(true, false));
    EXPECT_EQ(dialogueWindowTape, tape(true));
    EXPECT_TRUE(window_SpeakInHouse);
}

static void startWithFullPartyAtInn(EngineController &game) {
    game.startNewGame();
    game.tick(10);
    if (current_screen_type == SCREEN_NPC_DIALOGUE) {
        game.pressAndReleaseKey(PlatformKey::KEY_ESCAPE);
        game.tick(2);
    }
    ASSERT_TRUE(pParty->recruitRoster(4));
    ASSERT_TRUE(pParty->recruitRoster(34));
    ASSERT_TRUE(pParty->activateFromInn(1));
    ASSERT_TRUE(pParty->recruitRoster(2));
    ASSERT_EQ(pParty->activeCharacterCount(), 5);
    game.runGameRoutine([] { pParty->pCharacters[4].setBeacon(0, Duration::fromDays(7)); });
    Blob saved = game.saveGame();
    game.loadGame(saved);
    game.tick(5);
    ASSERT_TRUE(enterHouseThroughItsDoor(game, HouseId(185)));
    game.tick(8);
}

static void dismissAtInn(EngineController &game, int rosterId) {
    for (int click = 0; click < 2; click++) {
        engine->_messageQueue->addMessageCurrentFrame(UIMSG_InnClickDismiss, rosterId, 0);
        game.tick(2);
    }
}

static void leaveHouseSaveAndLoad(EngineController &game) {
    game.pressAndReleaseKey(PlatformKey::KEY_ESCAPE);
    game.tick(5);
    Blob saved = game.saveGame();
    game.loadGame(saved);
    game.tick(5);
}

// Dismissing a hired hero who was not the last in the party moved the 5th hero up a place, and loading the next save
// threw on that hero's Lloyd's Beacon picture.
GAME_TEST(MM8, Jaj13402_DismissEveryPlace) {
    REQUIRE_MM8();
    for (int place = 1; place < 5; place++) {
        SCOPED_TRACE(place);
        startWithFullPartyAtInn(game);
        int rosterId = pParty->pCharacters[place].rosterId;
        dismissAtInn(game, rosterId);
        ASSERT_FALSE(pParty->isRosterInParty(rosterId));
        leaveHouseSaveAndLoad(game);
        EXPECT_EQ(pParty->activeCharacterCount(), 4);
        EXPECT_TRUE(pParty->mm8Roster.isInInn(rosterId));
        if (place < 4) {
            const std::optional<LloydBeacon> &beacon = pParty->pCharacters[3].vBeacons[0];
            ASSERT_TRUE(beacon && beacon->image);
            EXPECT_EQ(beacon->image->width(), 92);
        }
        game.pressAndReleaseKey(PlatformKey::KEY_DIGIT_2);
        game.tick(2);
        EXPECT_EQ(pParty->activeCharacterIndex(), 1);
    }
}

// A hero rehired from the Inn after a save and load has a beacon without a picture, and a save written with that hero in
// the party could not be loaded.
GAME_TEST(MM8, Jaj13402_BeaconWithoutPicture) {
    REQUIRE_MM8();
    startWithFullPartyAtInn(game);
    int rosterId = pParty->pCharacters[4].rosterId;
    dismissAtInn(game, rosterId);
    leaveHouseSaveAndLoad(game);

    ASSERT_TRUE(enterHouseThroughItsDoor(game, HouseId(185)));
    game.tick(8);
    dismissAtInn(game, pParty->pCharacters[1].rosterId);
    engine->_messageQueue->addMessageCurrentFrame(UIMSG_InnClickBenchPortrait, rosterId, 0);
    game.tick(2);
    ASSERT_EQ(pParty->pCharacters[3].rosterId, rosterId);
    leaveHouseSaveAndLoad(game);

    ASSERT_EQ(pParty->activeCharacterCount(), 4);
    ASSERT_TRUE(pParty->pCharacters[3].vBeacons[0]);
    engine->_messageQueue->addMessageCurrentFrame(UIMSG_OnCastLloydsBeacon, Pid::character(3).packed(), 0);
    game.tick(5);
    EXPECT_EQ(current_screen_type, SCREEN_BOOKS);
}
