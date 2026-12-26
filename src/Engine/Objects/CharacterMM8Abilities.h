#pragma once

#include "Core/Time/Duration.h"
#include "Engine/Objects/CharacterEnums.h"
#include "Engine/Spells/SpellEnums.h"

/**
 * MM8 race innate abilities that have no MM7 analogue. These are meant to be called from a single
 * `gameType() == GAME_TYPE_MM8 && character->GetRace() == RACE_MM8_...`-guarded call site added to the
 * relevant existing combat/tick code (e.g. `Actor::DamageMonsterFromParty` for melee, `RegeneratePartyHealthMana`
 * for periodic effects, or `Character::GetBaseResistance` for passive stat bonuses), rather than by editing
 * that code's MM7 paths. One function (or function pair) per race here, one small guarded call site at the
 * relevant hook. Some traits have no formula worth extracting (Flight: see the guarded hook directly in
 * `_494035_timed_effects__water_walking_damage__etc`, Engine.cpp), and those keep only the guarded call site.
 */

/**
 * @param lifedrainDamage               The damage a Lifedrain bolt dealt, after the target's resistance.
 * @return                              HP the Vampire heals from that hit, a third of the damage (spells.txt row 111).
 */
int mm8VampireLifedrainHeal(int lifedrainDamage);

/** What mm8.exe stores for a resistance a class is immune to (0x48DD6B). */
inline constexpr int MM8_IMMUNE_RESISTANCE = 65000;

/**
 * The Regeneration skill's tick, mm8.exe 0x4920AE. The points in the skill do not count, only the rank.
 *
 * @param mastery                       Mastery of the Regeneration skill, `MASTERY_NONE` if untrained.
 * @return                              HP regained per 5-minute tick, on top of items and the Regeneration spell.
 */
int mm8RegenerationHpPerTick(Mastery mastery);

/**
 * The race bonuses of mm8.exe 0x48DD6B. It gives a Dragon none, the Dragons of `roster.txt` carry theirs as base
 * resistances. Knights, Clerics and Necromancers get the Spirit one.
 *
 * @param race                          An MM8 race, as tested by `isMm8Race`.
 * @param resistance                    One of `ATTRIBUTE_RESIST_FIRE`/`_AIR`/`_WATER`/`_EARTH`/`_MIND`/
 *                                       `_BODY`/`_SPIRIT`.
 * @return                              The race's innate bonus for that resistance, or 0 if none.
 */
int mm8RaceStartingResistanceBonus(Race race, Attribute resistance);

/**
 * Immunities of mm8.exe 0x48DD6B: Mind for Vampires, Mind and Body for Liches. Such a resistance is
 * `MM8_IMMUNE_RESISTANCE`. Only a Lich takes no damage at all (0x48CDA6), a Vampire's damage goes through the
 * ordinary resistance rolls against that value.
 *
 * @param classType                     An MM8 class.
 * @param resistance                    A resistance attribute.
 * @return                              Whether the class is immune.
 */
bool mm8IsImmune(Class classType, Attribute resistance);

/**
 * @param race                          An MM8 race, as tested by `isMm8Race`.
 * @return                              The skill the race has untrained from the start, per the table at mm8.exe
 *                                       0x4FDBE0, or `SKILL_INVALID`.
 */
Skill mm8RaceAbilitySkill(Race race);

/**
 * How long a racial ability of MM8 lasts, as the cast and impact code of mm8.exe counts it. `spells.txt` words three
 * of these differently: Charm at Master is an hour per point there too, not ten minutes, and the two single target
 * ranks of Fear are three and five minutes per point, with no base.
 *
 * @param spell                         A racial ability.
 * @param mastery                       Mastery of the racial skill.
 * @param skillLevel                    Points in the racial skill.
 * @return                              Duration of the buff the ability leaves, zero for an ability that leaves none.
 */
Duration racialSpellDuration(SpellId spell, Mastery mastery, int skillLevel);
