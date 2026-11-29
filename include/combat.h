#ifndef LAIN_COMBAT_H
#define LAIN_COMBAT_H

#include "game_types.h"
#include "inventory.h"

typedef enum
{
    ENEMY_BEHAVIOR_NONE,
    ENEMY_BEHAVIOR_DRAIN_ENERGY,
    ENEMY_BEHAVIOR_SELF_REPAIR,
    ENEMY_BEHAVIOR_ARMOR_PIERCE,
    ENEMY_BEHAVIOR_PERIODIC_SURGE,
    ENEMY_BEHAVIOR_COUNT
} EnemyBehavior;

// is our different enemies

typedef struct
{
    EnemyId id;
    const char *name;
    const char *description;
    int max_hp;
    int attack;
    int defense;
    uint32_t experience_reward;
    bool can_escape;
    EnemyBehavior behavior;
} EnemyDefinition;

// what exactly ability does

typedef enum
{
    ABILITY_EFFECT_DAMAGE,
    ABILITY_EFFECT_DEFENSE,
    ABILITY_EFFECT_HEAL,
    ABILITY_EFFECT_WEAKEN,
    ABILITY_EFFECT_COUNT
} AbilityEffect;

// ability definition

typedef struct
{
    AbilityId id;
    const char *name;
    const char *description;
    int energy_cost;
    AbilityEffect effect;
    int strength;
    unsigned int duration;
    bool targets_enemy;
} AbilityDefinition;

// game reaction on our actions

typedef enum
{
    COMBAT_RESULT_OK,
    COMBAT_RESULT_INVALID_ARGUMENT,
    COMBAT_RESULT_INVALID_STATE,
    COMBAT_RESULT_INVALID_ACTION,
    COMBAT_RESULT_INVALID_ENEMY,
    COMBAT_RESULT_INVALID_ABILITY,
    COMBAT_RESULT_NOT_ENOUGH_ENERGY,
    COMBAT_RESULT_EFFECT_NOT_APPLICABLE,
    COMBAT_RESULT_NOT_VICTORY,
    COMBAT_RESULT_ALREADY_CLAIMED,
    COMBAT_RESULT_CANNOT_ESCAPE,
    COMBAT_RESULT_OVERFLOW
} CombatResult;

// here we just define functions to write them at /lain/src/combat.c

const EnemyDefinition *combat_get_enemy_definition(EnemyId id);
const AbilityDefinition *combat_get_ability_definition(AbilityId id);
bool combat_catalog_validate(void);
bool combat_validate(const CombatState *combat);
bool combat_validate_player_state(const PlayerState *player,
                                  const EquipmentState *equipment);
unsigned int combat_max_level(void);
uint32_t combat_level_threshold(unsigned int level);
const char *combat_result_message(CombatResult result);

CombatResult combat_start(CombatState *combat, EnemyId enemy_id);
CombatResult combat_player_attack(CombatState *combat, PlayerState *player,
                                  const EquipmentState *equipment);
CombatResult combat_use_ability(CombatState *combat, PlayerState *player,
                                const EquipmentState *equipment,
                                AbilityId ability_id);
/*
 * Call only after an external player action (such as a successful inventory
 * consumable use) has succeeded. It requires a valid active encounter, no
 * existing pending turn, and a living player with valid effective attributes.
 * It registers one pending enemy turn and doesn't apply the external action
 * or duplicate inventory logic.
 */
CombatResult combat_register_successful_player_action(
    CombatState *combat, const PlayerState *player,
    const EquipmentState *equipment);
CombatResult combat_enemy_turn(CombatState *combat, PlayerState *player,
                               const EquipmentState *equipment);
CombatResult combat_escape(CombatState *combat);
CombatResult combat_claim_victory_reward(
    CombatState *combat, PlayerState *player,
    const EquipmentState *equipment, unsigned int *levels_gained);

#endif
