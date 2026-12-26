#include "Testing/Unit/UnitTest.h"

#include "Engine/Objects/CharacterMM8Abilities.h"

UNIT_TEST(CharacterMM8Abilities, VampireLifedrainHealIsAThirdOfDamageDealt) {
    EXPECT_EQ(mm8VampireLifedrainHeal(0), 0);
    EXPECT_EQ(mm8VampireLifedrainHeal(3), 1);
    EXPECT_EQ(mm8VampireLifedrainHeal(6), 2);
    EXPECT_EQ(mm8VampireLifedrainHeal(9), 3);
    EXPECT_EQ(mm8VampireLifedrainHeal(5), 1); // Rounds down, same as the game's other integer-division drains.
}

// mm8.exe 0x4920AE heals one hit point per rank of the Regeneration skill.
UNIT_TEST(CharacterMM8Abilities, RegenerationHpPerTickIsTheMasteryRank) {
    EXPECT_EQ(mm8RegenerationHpPerTick(MASTERY_NONE), 0);
    EXPECT_EQ(mm8RegenerationHpPerTick(MASTERY_NOVICE), 1);
    EXPECT_EQ(mm8RegenerationHpPerTick(MASTERY_GRANDMASTER), 4);
}

// The race bonuses of mm8.exe 0x48DD6B.
UNIT_TEST(CharacterMM8Abilities, RaceStartingResistanceBonusMatchesTheExe) {
    for (Attribute resistance : {ATTRIBUTE_RESIST_FIRE, ATTRIBUTE_RESIST_AIR, ATTRIBUTE_RESIST_WATER, ATTRIBUTE_RESIST_EARTH})
        EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_DARK_ELF, resistance), 5);
    EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_DARK_ELF, ATTRIBUTE_RESIST_MIND), 0);
    for (Attribute resistance : {ATTRIBUTE_RESIST_SPIRIT, ATTRIBUTE_RESIST_MIND, ATTRIBUTE_RESIST_BODY})
        EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_MINOTAUR, resistance), 5);
    EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_TROLL, ATTRIBUTE_RESIST_EARTH), 5);
    EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_TROLL, ATTRIBUTE_RESIST_BODY), 5);
    EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_TROLL, ATTRIBUTE_RESIST_WATER), 0);
    for (Race race : {RACE_MM8_KNIGHT, RACE_MM8_CLERIC, RACE_MM8_NECROMANCER}) {
        EXPECT_EQ(mm8RaceStartingResistanceBonus(race, ATTRIBUTE_RESIST_SPIRIT), 5);
        EXPECT_EQ(mm8RaceStartingResistanceBonus(race, ATTRIBUTE_RESIST_BODY), 0);
    }
    EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_MM8_DRAGON, ATTRIBUTE_RESIST_FIRE), 0);
    EXPECT_EQ(mm8RaceStartingResistanceBonus(RACE_HUMAN, ATTRIBUTE_RESIST_BODY), 0);
}

// The durations of the racial abilities, as the cast and impact code of mm8.exe counts them.
UNIT_TEST(CharacterMM8Abilities, RacialSpellDurationByMastery) {
    EXPECT_EQ(racialSpellDuration(SPELL_VAMPIRE_LEVITATE, MASTERY_EXPERT, 3), Duration::fromMinutes(30));
    EXPECT_EQ(racialSpellDuration(SPELL_VAMPIRE_LEVITATE, MASTERY_MASTER, 7), Duration::fromHours(7));
    EXPECT_EQ(racialSpellDuration(SPELL_VAMPIRE_LEVITATE, MASTERY_GRANDMASTER, 12), Duration::fromHours(36));
    // mm8.exe 0x42CAC2: five minutes a point below Master, one hour at Master, two hours at Grandmaster.
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_GLAMOUR, MASTERY_NOVICE, 4), Duration::fromMinutes(20));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_GLAMOUR, MASTERY_MASTER, 4), Duration::fromHours(4));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_GLAMOUR, MASTERY_GRANDMASTER, 4), Duration::fromHours(8));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_TRAVELERS_BOON, MASTERY_EXPERT, 4), Duration::fromHours(2));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_BLIND, MASTERY_MASTER, 7), Duration::fromMinutes(35));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_BLIND, MASTERY_GRANDMASTER, 7), Duration::fromMinutes(70));
    EXPECT_EQ(racialSpellDuration(SPELL_VAMPIRE_CHARM, MASTERY_MASTER, 7), Duration::fromHours(7));
    // mm8.exe 0x42CD23: ten minutes a point at every mastery from Novice to Grandmaster.
    EXPECT_EQ(racialSpellDuration(SPELL_VAMPIRE_MISTFORM, MASTERY_NOVICE, 10), Duration::fromMinutes(100));
    EXPECT_EQ(racialSpellDuration(SPELL_VAMPIRE_MISTFORM, MASTERY_GRANDMASTER, 10), Duration::fromMinutes(100));
    // mm8.exe 0x42CD86: three minutes a point at Novice and five above, with no base.
    EXPECT_EQ(racialSpellDuration(SPELL_DRAGON_FEAR, MASTERY_NOVICE, 4), Duration::fromMinutes(12));
    EXPECT_EQ(racialSpellDuration(SPELL_DRAGON_FEAR, MASTERY_EXPERT, 4), Duration::fromMinutes(20));
    EXPECT_EQ(racialSpellDuration(SPELL_DRAGON_FEAR, MASTERY_MASTER, 4), Duration::fromMinutes(20));
    EXPECT_EQ(racialSpellDuration(SPELL_DRAGON_FEAR, MASTERY_NOVICE, 5), Duration::fromMinutes(15));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_GLAMOUR, MASTERY_GRANDMASTER, 10), Duration::fromHours(20));
    EXPECT_EQ(racialSpellDuration(SPELL_DARK_ELF_DARKFIRE_BOLT, MASTERY_GRANDMASTER, 10), Duration());
}
