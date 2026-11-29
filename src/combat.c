// All functions and structures explained in corrisponding header file !!!

#include <limits.h>

#include "combat.h"

#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#define COMBAT_MAX_EFFECT_DURATION 10U
#define COMBAT_MAX_EFFECT_STRENGTH 100
#define LEVEL_HP_GROWTH 10
#define LEVEL_ENERGY_GROWTH 5
#define LEVEL_ATTACK_GROWTH 2
#define LEVEL_DEFENSE_GROWTH 1
#define ENEMY_ENERGY_DRAIN 4
#define ENEMY_SELF_REPAIR 5
#define ENEMY_ARMOR_PIERCE 5
#define ENEMY_SURGE_BONUS 8

static const EnemyDefinition enemy_catalog[] = {
    {ENEMY_STATIC_FRAGMENT, "Static Fragment",
     "A brittle shape assembled from broken signals.",
     24, 7, 1, 30, true, ENEMY_BEHAVIOR_NONE},
    {ENEMY_LOST_SIGNAL, "Lost Signal",
     "A searching pulse that drains nearby energy.",
     32, 9, 2, 45, true, ENEMY_BEHAVIOR_DRAIN_ENERGY},
    {ENEMY_MEMORY_PARASITE, "Memory Parasite",
     "A quiet presence that repairs itself from stolen recollections.",
     42, 10, 3, 60, true, ENEMY_BEHAVIOR_SELF_REPAIR},
    {ENEMY_DISTORTED_HUMAN, "Distorted Human",
     "A human outline rendered wrong by a fractured signal.",
     58, 13, 4, 80, true, ENEMY_BEHAVIOR_NONE},
    {ENEMY_WIRED_PHANTOM, "Wired Phantom",
     "A fast-moving echo that slips through defenses.",
     78, 15, 6, 120, false, ENEMY_BEHAVIOR_ARMOR_PIERCE},
    {ENEMY_CYBERNETIC_LAIN, "Cybernetic Lain",
     "A cold replica built from fragments of a familiar identity.",
     150, 18, 8, 300, false, ENEMY_BEHAVIOR_PERIODIC_SURGE}};

static const AbilityDefinition ability_catalog[] = {
    {ABILITY_SIGNAL_PULSE, "Signal Pulse",
     "Strike one enemy with a focused burst.", 8,
     ABILITY_EFFECT_DAMAGE, 18, 0, true},
    {ABILITY_FIREWALL, "Firewall",
     "Raise defense for the next two enemy turns.", 10,
     ABILITY_EFFECT_DEFENSE, 8, 2, false},
    {ABILITY_DATA_RECOVERY, "Data Recovery",
     "Restore up to 25 HP.", 12,
     ABILITY_EFFECT_HEAL, 25, 0, false},
    {ABILITY_GLITCH, "Glitch",
     "Reduce enemy attack for the next two enemy turns.", 9,
     ABILITY_EFFECT_WEAKEN, 6, 2, true},
    {ABILITY_REALITY_DISTORTION, "Reality Distortion",
     "Unmake the target with a costly burst.", 25,
     ABILITY_EFFECT_DAMAGE, 48, 0, true}};

// exp required for each lvl

static const uint32_t level_thresholds[] = {
    0U, 0U, 100U, 250U, 450U, 700U};

static bool enemy_id_is_valid(EnemyId id)
{
    return id > ENEMY_NONE && id < ENEMY_COUNT;
}

static bool ability_id_is_valid(AbilityId id)
{
    return id > ABILITY_NONE && id < ABILITY_COUNT;
}

static bool add_int(int value, int amount, int *result)
{
    if (result == NULL || value < 0 || amount < 0 ||
        value > INT_MAX - amount)
    {
        return false;
    }

    *result = value + amount;
    return true;
}

static int subtract_floor_zero(int value, int amount)
{
    return amount >= value ? 0 : value - amount;
}

static int damage_after_defense(int attack, int defense)
{
    if (attack <= defense)
    {
        return 1;
    }
    return attack - defense;
}

const EnemyDefinition *combat_get_enemy_definition(EnemyId id)
{
    if (!enemy_id_is_valid(id))
    {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_COUNT(enemy_catalog); ++i)
    {
        if (enemy_catalog[i].id == id)
        {
            return &enemy_catalog[i];
        }
    }
    return NULL;
}

const AbilityDefinition *combat_get_ability_definition(AbilityId id)
{
    if (!ability_id_is_valid(id))
    {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_COUNT(ability_catalog); ++i)
    {
        if (ability_catalog[i].id == id)
        {
            return &ability_catalog[i];
        }
    }
    return NULL;
}

unsigned int combat_max_level(void)
{
    return (unsigned int)(ARRAY_COUNT(level_thresholds) - 1);
}

uint32_t combat_level_threshold(unsigned int level)
{
    if (level == 0 || level >= ARRAY_COUNT(level_thresholds))
    {
        return UINT32_MAX;
    }
    return level_thresholds[level];
}

bool combat_catalog_validate(void)
{
    bool seen_enemies[ENEMY_COUNT] = {false};
    bool seen_abilities[ABILITY_COUNT] = {false};

    if (ARRAY_COUNT(enemy_catalog) != ENEMY_COUNT - 1 ||
        ARRAY_COUNT(ability_catalog) != ABILITY_COUNT - 1 ||
        ARRAY_COUNT(level_thresholds) < 6 ||
        level_thresholds[0] != 0 || level_thresholds[1] != 0)
    {
        return false;
    }

    for (size_t i = 0; i < ARRAY_COUNT(enemy_catalog); ++i)
    {
        const EnemyDefinition *enemy = &enemy_catalog[i];

        if (!enemy_id_is_valid(enemy->id) || seen_enemies[enemy->id] ||
            enemy->name == NULL || enemy->name[0] == '\0' ||
            enemy->description == NULL || enemy->description[0] == '\0' ||
            enemy->max_hp <= 0 || enemy->attack < 0 ||
            enemy->defense < 0 || enemy->experience_reward == 0 ||
            enemy->behavior < ENEMY_BEHAVIOR_NONE ||
            enemy->behavior >= ENEMY_BEHAVIOR_COUNT)
        {
            return false;
        }
        seen_enemies[enemy->id] = true;
    }

    for (size_t i = 1; i < ENEMY_COUNT; ++i)
    {
        if (!seen_enemies[i])
        {
            return false;
        }
    }

    for (size_t i = 0; i < ARRAY_COUNT(ability_catalog); ++i)
    {
        const AbilityDefinition *ability = &ability_catalog[i];

        if (!ability_id_is_valid(ability->id) ||
            seen_abilities[ability->id] ||
            ability->name == NULL || ability->name[0] == '\0' ||
            ability->description == NULL ||
            ability->description[0] == '\0' ||
            ability->energy_cost < 0 ||
            ability->effect < ABILITY_EFFECT_DAMAGE ||
            ability->effect >= ABILITY_EFFECT_COUNT ||
            ability->strength <= 0 ||
            ability->strength > COMBAT_MAX_EFFECT_STRENGTH)
        {
            return false;
        }
        if ((ability->effect == ABILITY_EFFECT_DEFENSE ||
             ability->effect == ABILITY_EFFECT_WEAKEN) &&
            (ability->duration == 0 ||
             ability->duration > COMBAT_MAX_EFFECT_DURATION))
        {
            return false;
        }
        if (ability->effect != ABILITY_EFFECT_DEFENSE &&
            ability->effect != ABILITY_EFFECT_WEAKEN &&
            ability->duration != 0)
        {
            return false;
        }
        if ((ability->effect == ABILITY_EFFECT_DAMAGE ||
             ability->effect == ABILITY_EFFECT_WEAKEN) !=
            ability->targets_enemy)
        {
            return false;
        }
        seen_abilities[ability->id] = true;
    }

    for (size_t i = 1; i < ABILITY_COUNT; ++i)
    {
        if (!seen_abilities[i])
        {
            return false;
        }
    }

    for (size_t i = 2; i < ARRAY_COUNT(level_thresholds); ++i)
    {
        if (level_thresholds[i] <= level_thresholds[i - 1])
        {
            return false;
        }
    }

    return true;
}

static bool player_state_valid(const PlayerState *player,
                               const EquipmentState *equipment)
{
    EffectiveAttributes effective;
    unsigned int expected_level = 1;

    if (player == NULL || equipment == NULL ||
        player->level == 0 || player->level > combat_max_level())
    {
        return false;
    }

    for (unsigned int level = 2; level <= combat_max_level(); ++level)
    {
        if (player->experience >= combat_level_threshold(level))
        {
            expected_level = level;
        }
    }
    if (expected_level != player->level)
    {
        return false;
    }

    return inventory_calculate_effective_attributes(
               player, equipment, &effective) == INVENTORY_RESULT_OK;
}

bool combat_validate_player_state(const PlayerState *player,
                                  const EquipmentState *equipment)
{
    return player_state_valid(player, equipment);
}

bool combat_validate(const CombatState *combat)
{
    const EnemyDefinition *enemy;

    if (combat == NULL || !combat_catalog_validate())
    {
        return false;
    }
    if (combat->player_defense.defense_bonus < 0 ||
        combat->player_defense.defense_bonus >
            COMBAT_MAX_EFFECT_STRENGTH ||
        combat->player_defense.turns_remaining >
            COMBAT_MAX_EFFECT_DURATION ||
        combat->enemy_weakness.attack_penalty < 0 ||
        combat->enemy_weakness.attack_penalty >
            COMBAT_MAX_EFFECT_STRENGTH ||
        combat->enemy_weakness.turns_remaining >
            COMBAT_MAX_EFFECT_DURATION ||
        ((combat->player_defense.turns_remaining == 0) !=
         (combat->player_defense.defense_bonus == 0)) ||
        ((combat->enemy_weakness.turns_remaining == 0) !=
         (combat->enemy_weakness.attack_penalty == 0)))
    {
        return false;
    }

    if (combat->outcome == COMBAT_OUTCOME_NOT_STARTED)
    {
        return combat->enemy.enemy_id == ENEMY_NONE &&
               combat->enemy.current_hp == 0 &&
               !combat->enemy_turn_pending && !combat->reward_claimed &&
               combat->player_defense.turns_remaining == 0 &&
               combat->enemy_weakness.turns_remaining == 0 &&
               combat->enemy_turn_count == 0;
    }
    if (combat->outcome < COMBAT_OUTCOME_ACTIVE ||
        combat->outcome > COMBAT_OUTCOME_ESCAPED ||
        !enemy_id_is_valid(combat->enemy.enemy_id))
    {
        return false;
    }

    enemy = combat_get_enemy_definition(combat->enemy.enemy_id);
    if (enemy == NULL || combat->enemy.current_hp < 0 ||
        combat->enemy.current_hp > enemy->max_hp)
    {
        return false;
    }
    if (combat->reward_claimed &&
        combat->outcome != COMBAT_OUTCOME_VICTORY)
    {
        return false;
    }
    if (combat->outcome == COMBAT_OUTCOME_ACTIVE)
    {
        return combat->enemy.current_hp > 0;
    }
    if (combat->enemy_turn_pending)
    {
        return false;
    }
    if (combat->outcome == COMBAT_OUTCOME_VICTORY)
    {
        return combat->enemy.current_hp == 0;
    }
    return combat->enemy.current_hp > 0;
}

const char *combat_result_message(CombatResult result)
{
    switch (result)
    {
    case COMBAT_RESULT_OK:
        return "Combat action completed.";
    case COMBAT_RESULT_INVALID_ARGUMENT:
        return "Invalid combat request.";
    case COMBAT_RESULT_INVALID_STATE:
        return "Combat or player state is invalid.";
    case COMBAT_RESULT_INVALID_ACTION:
        return "That action is not available now.";
    case COMBAT_RESULT_INVALID_ENEMY:
        return "Enemy definition is invalid.";
    case COMBAT_RESULT_INVALID_ABILITY:
        return "Ability is invalid.";
    case COMBAT_RESULT_NOT_ENOUGH_ENERGY:
        return "Not enough energy.";
    case COMBAT_RESULT_EFFECT_NOT_APPLICABLE:
        return "That ability's effect cannot be applied now.";
    case COMBAT_RESULT_NOT_VICTORY:
        return "Victory rewards are not available.";
    case COMBAT_RESULT_ALREADY_CLAIMED:
        return "Victory reward has already been claimed.";
    case COMBAT_RESULT_CANNOT_ESCAPE:
        return "Escape is impossible from this encounter.";
    case COMBAT_RESULT_OVERFLOW:
        return "Combat progression exceeds supported limits.";
    }
    return "Unknown combat result.";
}

CombatResult combat_start(CombatState *combat, EnemyId enemy_id)
{
    const EnemyDefinition *enemy;
    CombatState candidate;

    if (combat == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (!combat_validate(combat))
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    enemy = combat_get_enemy_definition(enemy_id);
    if (enemy == NULL)
    {
        return COMBAT_RESULT_INVALID_ENEMY;
    }
    if (combat->outcome == COMBAT_OUTCOME_ACTIVE ||
        (combat->outcome == COMBAT_OUTCOME_VICTORY &&
         !combat->reward_claimed))
    {
        return COMBAT_RESULT_INVALID_ACTION;
    }

    candidate = (CombatState){0};
    candidate.outcome = COMBAT_OUTCOME_ACTIVE;
    candidate.enemy.enemy_id = enemy_id;
    candidate.enemy.current_hp = enemy->max_hp;
    *combat = candidate;
    return COMBAT_RESULT_OK;
}

static CombatResult validate_player_action(const CombatState *combat,
                                           const PlayerState *player,
                                           const EquipmentState *equipment)
{
    if (!combat_validate(combat) ||
        combat->outcome != COMBAT_OUTCOME_ACTIVE ||
        combat->enemy_turn_pending)
    {
        return COMBAT_RESULT_INVALID_ACTION;
    }
    if (!player_state_valid(player, equipment) || player->current_hp <= 0)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    return COMBAT_RESULT_OK;
}

CombatResult combat_player_attack(CombatState *combat, PlayerState *player,
                                  const EquipmentState *equipment)
{
    EffectiveAttributes effective;
    CombatState candidate;
    const EnemyDefinition *enemy;
    int damage;
    CombatResult result;

    if (combat == NULL || player == NULL || equipment == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    result = validate_player_action(combat, player, equipment);
    if (result != COMBAT_RESULT_OK)
    {
        return result;
    }
    if (inventory_calculate_effective_attributes(
            player, equipment, &effective) != INVENTORY_RESULT_OK)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    enemy = combat_get_enemy_definition(combat->enemy.enemy_id);
    if (enemy == NULL)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    damage = damage_after_defense(effective.attack, enemy->defense);
    candidate = *combat;
    candidate.enemy.current_hp = subtract_floor_zero(
        candidate.enemy.current_hp, damage);
    if (candidate.enemy.current_hp == 0)
    {
        candidate.outcome = COMBAT_OUTCOME_VICTORY;
        candidate.enemy_turn_pending = false;
    }
    else
    {
        candidate.enemy_turn_pending = true;
    }
    *combat = candidate;
    return COMBAT_RESULT_OK;
}

CombatResult combat_use_ability(CombatState *combat, PlayerState *player,
                                const EquipmentState *equipment,
                                AbilityId ability_id)
{
    const AbilityDefinition *ability;
    const EnemyDefinition *enemy;
    EffectiveAttributes effective;
    CombatState candidate_combat;
    PlayerState candidate_player;
    CombatResult result;

    if (combat == NULL || player == NULL || equipment == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    result = validate_player_action(combat, player, equipment);
    if (result != COMBAT_RESULT_OK)
    {
        return result;
    }
    ability = combat_get_ability_definition(ability_id);
    if (ability == NULL)
    {
        return COMBAT_RESULT_INVALID_ABILITY;
    }
    if (player->current_energy < ability->energy_cost)
    {
        return COMBAT_RESULT_NOT_ENOUGH_ENERGY;
    }
    if (inventory_calculate_effective_attributes(
            player, equipment, &effective) != INVENTORY_RESULT_OK)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    enemy = combat_get_enemy_definition(combat->enemy.enemy_id);
    if (enemy == NULL)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    if (ability->effect == ABILITY_EFFECT_HEAL &&
        player->current_hp >= effective.max_hp)
    {
        return COMBAT_RESULT_EFFECT_NOT_APPLICABLE;
    }
    candidate_combat = *combat;
    candidate_player = *player;
    candidate_player.current_energy -= ability->energy_cost;

    switch (ability->effect)
    {
    case ABILITY_EFFECT_DAMAGE:
    {
        int damage = damage_after_defense(
            ability->strength, enemy->defense);
        candidate_combat.enemy.current_hp = subtract_floor_zero(
            candidate_combat.enemy.current_hp, damage);
        break;
    }
    case ABILITY_EFFECT_DEFENSE:
        candidate_combat.player_defense.defense_bonus =
            ability->strength;
        candidate_combat.player_defense.turns_remaining =
            ability->duration;
        break;
    case ABILITY_EFFECT_HEAL:
    {
        int room = effective.max_hp - candidate_player.current_hp;
        int restored = ability->strength < room ? ability->strength : room;
        candidate_player.current_hp += restored;
        break;
    }
    case ABILITY_EFFECT_WEAKEN:
        candidate_combat.enemy_weakness.attack_penalty =
            ability->strength;
        candidate_combat.enemy_weakness.turns_remaining =
            ability->duration;
        break;
    default:
        return COMBAT_RESULT_INVALID_ABILITY;
    }

    if (candidate_combat.enemy.current_hp == 0)
    {
        candidate_combat.outcome = COMBAT_OUTCOME_VICTORY;
        candidate_combat.enemy_turn_pending = false;
    }
    else
    {
        candidate_combat.enemy_turn_pending = true;
    }
    *combat = candidate_combat;
    *player = candidate_player;
    return COMBAT_RESULT_OK;
}

CombatResult combat_register_successful_player_action(
    CombatState *combat, const PlayerState *player,
    const EquipmentState *equipment)
{
    CombatState candidate;

    if (combat == NULL || player == NULL || equipment == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (!combat_validate(combat) ||
        combat->outcome != COMBAT_OUTCOME_ACTIVE ||
        combat->enemy_turn_pending ||
        !player_state_valid(player, equipment) || player->current_hp <= 0)
    {
        return COMBAT_RESULT_INVALID_ACTION;
    }

    candidate = *combat;
    candidate.enemy_turn_pending = true;
    *combat = candidate;
    return COMBAT_RESULT_OK;
}

static int enemy_attack_for_turn(const CombatState *combat,
                                 const EnemyDefinition *enemy)
{
    int attack = enemy->attack;

    if (enemy->behavior == ENEMY_BEHAVIOR_PERIODIC_SURGE &&
        combat->enemy_turn_count % 3U == 2U)
    {
        attack += ENEMY_SURGE_BONUS;
    }
    if (combat->enemy_weakness.turns_remaining > 0)
    {
        attack = subtract_floor_zero(
            attack, combat->enemy_weakness.attack_penalty);
    }
    return attack;
}

static int player_defense_for_turn(const CombatState *combat,
                                   const EnemyDefinition *enemy,
                                   int attack,
                                   int base_defense)
{
    int defense = base_defense;
    int damage;

    if (enemy->behavior == ENEMY_BEHAVIOR_ARMOR_PIERCE)
    {
        defense = subtract_floor_zero(defense, ENEMY_ARMOR_PIERCE);
    }
    damage = damage_after_defense(attack, defense);
    if (combat->player_defense.turns_remaining > 0)
    {
        damage = subtract_floor_zero(
            damage, combat->player_defense.defense_bonus);
        if (damage == 0)
        {
            damage = 1;
        }
    }
    return damage;
}

CombatResult combat_enemy_turn(CombatState *combat, PlayerState *player,
                               const EquipmentState *equipment)
{
    const EnemyDefinition *enemy;
    EffectiveAttributes effective;
    CombatState candidate_combat;
    PlayerState candidate_player;
    int attack;
    int damage;

    if (combat == NULL || player == NULL || equipment == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (!combat_validate(combat) ||
        combat->outcome != COMBAT_OUTCOME_ACTIVE ||
        !combat->enemy_turn_pending)
    {
        return COMBAT_RESULT_INVALID_ACTION;
    }
    if (!player_state_valid(player, equipment) || player->current_hp <= 0 ||
        inventory_calculate_effective_attributes(
            player, equipment, &effective) != INVENTORY_RESULT_OK)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    enemy = combat_get_enemy_definition(combat->enemy.enemy_id);
    if (enemy == NULL)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    candidate_combat = *combat;
    candidate_player = *player;
    attack = enemy_attack_for_turn(combat, enemy);
    damage = player_defense_for_turn(
        combat, enemy, attack, effective.defense);
    candidate_player.current_hp = subtract_floor_zero(
        candidate_player.current_hp, damage);

    if (enemy->behavior == ENEMY_BEHAVIOR_DRAIN_ENERGY)
    {
        candidate_player.current_energy = subtract_floor_zero(
            candidate_player.current_energy, ENEMY_ENERGY_DRAIN);
    }
    else if (enemy->behavior == ENEMY_BEHAVIOR_SELF_REPAIR &&
             candidate_combat.enemy.current_hp > 0)
    {
        int room = enemy->max_hp - candidate_combat.enemy.current_hp;
        int restored = ENEMY_SELF_REPAIR < room
                           ? ENEMY_SELF_REPAIR
                           : room;
        candidate_combat.enemy.current_hp += restored;
    }

    if (candidate_combat.player_defense.turns_remaining > 0)
    {
        --candidate_combat.player_defense.turns_remaining;
        if (candidate_combat.player_defense.turns_remaining == 0)
        {
            candidate_combat.player_defense.defense_bonus = 0;
        }
    }
    if (candidate_combat.enemy_weakness.turns_remaining > 0)
    {
        --candidate_combat.enemy_weakness.turns_remaining;
        if (candidate_combat.enemy_weakness.turns_remaining == 0)
        {
            candidate_combat.enemy_weakness.attack_penalty = 0;
        }
    }
    if (candidate_combat.enemy_turn_count < UINT_MAX)
    {
        ++candidate_combat.enemy_turn_count;
    }

    candidate_combat.enemy_turn_pending = false;
    if (candidate_player.current_hp == 0)
    {
        candidate_combat.outcome = COMBAT_OUTCOME_DEFEAT;
        candidate_combat.enemy_turn_pending = false;
    }

    *combat = candidate_combat;
    *player = candidate_player;
    return COMBAT_RESULT_OK;
}

CombatResult combat_escape(CombatState *combat)
{
    const EnemyDefinition *enemy;
    CombatState candidate;

    if (combat == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (!combat_validate(combat) ||
        combat->outcome != COMBAT_OUTCOME_ACTIVE ||
        combat->enemy_turn_pending)
    {
        return COMBAT_RESULT_INVALID_ACTION;
    }
    enemy = combat_get_enemy_definition(combat->enemy.enemy_id);
    if (enemy == NULL)
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    if (!enemy->can_escape)
    {
        return COMBAT_RESULT_CANNOT_ESCAPE;
    }

    candidate = *combat;
    candidate.outcome = COMBAT_OUTCOME_ESCAPED;
    candidate.enemy_turn_pending = false;
    *combat = candidate;
    return COMBAT_RESULT_OK;
}

CombatResult combat_claim_victory_reward(
    CombatState *combat, PlayerState *player,
    const EquipmentState *equipment, unsigned int *levels_gained)
{
    const EnemyDefinition *enemy;
    CombatState candidate_combat;
    PlayerState candidate_player;
    unsigned int gained_levels = 0;

    if (combat == NULL || player == NULL || equipment == NULL)
    {
        return COMBAT_RESULT_INVALID_ARGUMENT;
    }
    if (!combat_validate(combat))
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    if (combat->outcome != COMBAT_OUTCOME_VICTORY)
    {
        return COMBAT_RESULT_NOT_VICTORY;
    }
    if (combat->reward_claimed)
    {
        return COMBAT_RESULT_ALREADY_CLAIMED;
    }
    if (!player_state_valid(player, equipment))
    {
        return COMBAT_RESULT_INVALID_STATE;
    }
    enemy = combat_get_enemy_definition(combat->enemy.enemy_id);
    if (enemy == NULL ||
        UINT32_MAX - player->experience < enemy->experience_reward)
    {
        return COMBAT_RESULT_OVERFLOW;
    }

    candidate_player = *player;
    candidate_combat = *combat;
    candidate_player.experience += enemy->experience_reward;
    while (candidate_player.level < combat_max_level() &&
           candidate_player.experience >=
               combat_level_threshold(candidate_player.level + 1))
    {
        EffectiveAttributes effective;
        int next_value;

        if (!add_int(candidate_player.base_attributes.max_hp,
                     LEVEL_HP_GROWTH, &next_value))
        {
            return COMBAT_RESULT_OVERFLOW;
        }
        candidate_player.base_attributes.max_hp = next_value;
        if (!add_int(candidate_player.base_attributes.max_energy,
                     LEVEL_ENERGY_GROWTH, &next_value))
        {
            return COMBAT_RESULT_OVERFLOW;
        }
        candidate_player.base_attributes.max_energy = next_value;
        if (!add_int(candidate_player.base_attributes.attack,
                     LEVEL_ATTACK_GROWTH, &next_value))
        {
            return COMBAT_RESULT_OVERFLOW;
        }
        candidate_player.base_attributes.attack = next_value;
        if (!add_int(candidate_player.base_attributes.defense,
                     LEVEL_DEFENSE_GROWTH, &next_value))
        {
            return COMBAT_RESULT_OVERFLOW;
        }
        candidate_player.base_attributes.defense = next_value;
        ++candidate_player.level;
        ++gained_levels;

        if (inventory_calculate_effective_attributes(
                &candidate_player, equipment, &effective) !=
            INVENTORY_RESULT_OK)
        {
            return COMBAT_RESULT_OVERFLOW;
        }
        {
            int room = effective.max_hp - candidate_player.current_hp;
            int restored = LEVEL_HP_GROWTH < room
                               ? LEVEL_HP_GROWTH
                               : room;
            candidate_player.current_hp += restored;
        }
    }

    if (!player_state_valid(&candidate_player, equipment))
    {
        return COMBAT_RESULT_INVALID_STATE;
    }

    candidate_combat.reward_claimed = true;
    *player = candidate_player;
    *combat = candidate_combat;
    if (levels_gained != NULL)
    {
        *levels_gained = gained_levels;
    }
    return COMBAT_RESULT_OK;
}

#undef ARRAY_COUNT
