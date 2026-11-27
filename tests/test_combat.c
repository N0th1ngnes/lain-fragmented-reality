#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "combat.h"

static PlayerState make_player(void)
{
    PlayerState player = {0};

    strcpy(player.name, "Combat Tester");
    player.base_attributes = (BaseAttributes){100, 50, 10, 5};
    player.current_hp = 100;
    player.current_energy = 50;
    player.level = 1;
    return player;
}

static void initialize_combat(CombatState *combat, EnemyId enemy_id)
{
    *combat = (CombatState){0};
    assert(combat_start(combat, enemy_id) == COMBAT_RESULT_OK);
}

static void assert_player_equal(const PlayerState *left,
                               const PlayerState *right)
{
    assert(memcmp(left->name, right->name, sizeof(left->name)) == 0);
    assert(left->base_attributes.max_hp == right->base_attributes.max_hp);
    assert(left->base_attributes.max_energy ==
           right->base_attributes.max_energy);
    assert(left->base_attributes.attack == right->base_attributes.attack);
    assert(left->base_attributes.defense == right->base_attributes.defense);
    assert(left->current_hp == right->current_hp);
    assert(left->current_energy == right->current_energy);
    assert(left->level == right->level);
    assert(left->experience == right->experience);
}

static void assert_combat_equal(const CombatState *left,
                               const CombatState *right)
{
    assert(left->outcome == right->outcome);
    assert(left->enemy.enemy_id == right->enemy.enemy_id);
    assert(left->enemy.current_hp == right->enemy.current_hp);
    assert(left->player_defense.defense_bonus ==
           right->player_defense.defense_bonus);
    assert(left->player_defense.turns_remaining ==
           right->player_defense.turns_remaining);
    assert(left->enemy_weakness.attack_penalty ==
           right->enemy_weakness.attack_penalty);
    assert(left->enemy_weakness.turns_remaining ==
           right->enemy_weakness.turns_remaining);
    assert(left->enemy_turn_pending == right->enemy_turn_pending);
    assert(left->reward_claimed == right->reward_claimed);
    assert(left->enemy_turn_count == right->enemy_turn_count);
}

static void start_player_action(CombatState *combat, PlayerState *player,
                               const EquipmentState *equipment)
{
    assert(combat_register_successful_player_action(
               combat, player, equipment) == COMBAT_RESULT_OK);
}

static void kill_enemy(CombatState *combat, PlayerState *player,
                       const EquipmentState *equipment)
{
    player->base_attributes.attack = 1000;
    assert(combat_player_attack(combat, player, equipment) ==
           COMBAT_RESULT_OK);
    assert(combat->outcome == COMBAT_OUTCOME_VICTORY);
    assert(!combat->enemy_turn_pending);
}

static void test_catalog_and_start(void)
{
    CombatState combat = {0};
    CombatState before = combat;

    assert(combat_catalog_validate());
    assert(combat_max_level() >= 5);
    assert(combat_level_threshold(1) == 0);
    assert(combat_level_threshold(5) == 700);
    assert(combat_level_threshold(combat_max_level() + 1) == UINT32_MAX);
    for (int id = 1; id < ENEMY_COUNT; ++id) {
        const EnemyDefinition *enemy =
            combat_get_enemy_definition((EnemyId)id);
        assert(enemy != NULL && enemy->id == (EnemyId)id);
    }
    for (int id = 1; id < ABILITY_COUNT; ++id) {
        const AbilityDefinition *ability =
            combat_get_ability_definition((AbilityId)id);
        assert(ability != NULL && ability->id == (AbilityId)id);
    }
    assert(combat_get_enemy_definition(ENEMY_NONE) == NULL);
    assert(combat_get_enemy_definition((EnemyId)ENEMY_COUNT) == NULL);
    assert(combat_get_ability_definition(ABILITY_NONE) == NULL);
    assert(combat_get_ability_definition((AbilityId)ABILITY_COUNT) == NULL);
    assert(combat_validate(&combat));
    assert(combat_start(&combat, (EnemyId)ENEMY_COUNT) ==
           COMBAT_RESULT_INVALID_ENEMY);
    assert_combat_equal(&combat, &before);
    assert(combat_start(&combat, ENEMY_STATIC_FRAGMENT) ==
           COMBAT_RESULT_OK);
    assert(combat.outcome == COMBAT_OUTCOME_ACTIVE);
    assert(!combat.enemy_turn_pending);
    assert(combat_validate(&combat));
}

static void test_enemy_turn_pending_contract(void)
{
    CombatState combat;
    CombatState before;
    PlayerState player = make_player();
    EquipmentState equipment;
    PlayerState before_player;

    assert(equipment_initialize(&equipment));
    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);

    before = combat;
    before_player = player;
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert_combat_equal(&combat, &before);
    assert_player_equal(&player, &before_player);

    assert(combat_player_attack(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(combat.enemy_turn_pending);
    before = combat;
    before_player = player;
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(!combat.enemy_turn_pending);
    assert(combat.enemy_turn_count == 1);
    before = combat;
    before_player = player;
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert_combat_equal(&combat, &before);
    assert_player_equal(&player, &before_player);

    before = combat;
    assert(combat_register_successful_player_action(
               &combat, &player, &equipment) == COMBAT_RESULT_OK);
    assert(combat.enemy_turn_pending);
    assert(combat_register_successful_player_action(
               &combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(combat.enemy_turn_pending);
    before.enemy_turn_pending = true;
    assert_combat_equal(&combat, &before);
}

static void test_attack_abilities_and_effects(void)
{
    CombatState combat;
    PlayerState player = make_player();
    EquipmentState equipment;
    int enemy_hp;

    assert(equipment_initialize(&equipment));
    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    enemy_hp = combat.enemy.current_hp;
    assert(combat_player_attack(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(combat.enemy.current_hp == enemy_hp - 9);
    assert(combat.enemy_turn_pending);

    {
        CombatState before = combat;
        PlayerState before_player = player;
        assert(combat_use_ability(&combat, &player, &equipment,
                                  ABILITY_SIGNAL_PULSE) ==
               COMBAT_RESULT_INVALID_ACTION);
        assert_combat_equal(&combat, &before);
        assert_player_equal(&player, &before_player);
    }
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(player.current_hp == 98);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player.current_energy = 7;
    {
        CombatState before = combat;
        PlayerState before_player = player;
        assert(combat_use_ability(&combat, &player, &equipment,
                                  ABILITY_SIGNAL_PULSE) ==
               COMBAT_RESULT_NOT_ENOUGH_ENERGY);
        assert_combat_equal(&combat, &before);
        assert_player_equal(&player, &before_player);
    }

    player.current_energy = 50;
    player.current_hp = 75;
    assert(combat_use_ability(&combat, &player, &equipment,
                              ABILITY_DATA_RECOVERY) == COMBAT_RESULT_OK);
    assert(player.current_hp == 100);
    assert(player.current_energy == 38);
    assert(combat.enemy_turn_pending);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(combat.player_defense.turns_remaining == 0);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player.current_energy = 50;
    player.current_hp = 100;
    {
        CombatState before = combat;
        PlayerState before_player = player;
        assert(combat_use_ability(&combat, &player, &equipment,
                                  ABILITY_DATA_RECOVERY) ==
               COMBAT_RESULT_EFFECT_NOT_APPLICABLE);
        assert_combat_equal(&combat, &before);
        assert_player_equal(&player, &before_player);
    }

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player.current_energy = 50;
    assert(combat_use_ability(&combat, &player, &equipment,
                              ABILITY_FIREWALL) == COMBAT_RESULT_OK);
    assert(combat.player_defense.defense_bonus == 8);
    assert(combat.player_defense.turns_remaining == 2);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(combat.player_defense.turns_remaining == 1);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);

    initialize_combat(&combat, ENEMY_LOST_SIGNAL);
    player.current_energy = 50;
    player.current_hp = 100;
    assert(combat_use_ability(&combat, &player, &equipment,
                              ABILITY_GLITCH) == COMBAT_RESULT_OK);
    assert(combat.enemy_weakness.attack_penalty == 6);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(player.current_hp == 99);
    assert(player.current_energy == 37);
    assert(combat.enemy_weakness.turns_remaining == 1);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player.current_energy = 50;
    player.base_attributes.attack = 100;
    assert(combat_use_ability(&combat, &player, &equipment,
                              ABILITY_REALITY_DISTORTION) ==
           COMBAT_RESULT_OK);
    assert(combat.outcome == COMBAT_OUTCOME_VICTORY);
    assert(!combat.enemy_turn_pending);
    assert(player.current_energy == 25);
}

static void test_external_action_registration_and_terminal_states(void)
{
    CombatState combat;
    PlayerState player = make_player();
    EquipmentState equipment;
    CombatState before;
    PlayerState before_player;

    assert(equipment_initialize(&equipment));
    initialize_combat(&combat, ENEMY_CYBERNETIC_LAIN);
    before = combat;
    assert(combat_escape(&combat) == COMBAT_RESULT_CANNOT_ESCAPE);
    assert_combat_equal(&combat, &before);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    assert(combat_escape(&combat) == COMBAT_RESULT_OK);
    assert(combat.outcome == COMBAT_OUTCOME_ESCAPED);
    assert(!combat.enemy_turn_pending);
    before = combat;
    before_player = player;
    {
        unsigned int levels_gained = 10;

        assert(combat_claim_victory_reward(
                   &combat, &player, &equipment, &levels_gained) ==
               COMBAT_RESULT_NOT_VICTORY);
        assert(levels_gained == 10);
    }
    assert(combat_player_attack(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert(combat_register_successful_player_action(
               &combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert_combat_equal(&combat, &before);
    assert_player_equal(&player, &before_player);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player.current_hp = 1;
    start_player_action(&combat, &player, &equipment);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(combat.outcome == COMBAT_OUTCOME_DEFEAT);
    assert(!combat.enemy_turn_pending);
    before = combat;
    before_player = player;
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, NULL) ==
           COMBAT_RESULT_NOT_VICTORY);
    assert_combat_equal(&combat, &before);
    assert_player_equal(&player, &before_player);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert_combat_equal(&combat, &before);
    assert_player_equal(&player, &before_player);
}

static void test_item_action_pending_turn_registration(void)
{
    CombatState combat;
    CombatState before_combat;
    PlayerState player = make_player();
    PlayerState before_player;
    EquipmentState equipment;
    InventoryState inventory;
    InventoryState before_inventory;

    assert(equipment_initialize(&equipment));
    assert(inventory_initialize(&inventory));
    assert(inventory_add_item(&inventory, ITEM_SMALL_MEDICAL_PACK, 2) ==
           INVENTORY_RESULT_OK);
    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player.current_hp = 70;

    before_combat = combat;
    before_player = player;
    before_inventory = inventory;
    assert(inventory_use_consumable(
               &inventory, &equipment, &player, ITEM_ENERGY_DRINK) ==
           INVENTORY_RESULT_ITEM_NOT_FOUND);
    assert_combat_equal(&combat, &before_combat);
    assert_player_equal(&player, &before_player);
    assert(inventory.slot_count == before_inventory.slot_count);
    assert(inventory.slots[0].item_id ==
           before_inventory.slots[0].item_id);
    assert(inventory.slots[0].quantity ==
           before_inventory.slots[0].quantity);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert_combat_equal(&combat, &before_combat);

    assert(inventory_use_consumable(
               &inventory, &equipment, &player,
               ITEM_SMALL_MEDICAL_PACK) == INVENTORY_RESULT_OK);
    assert(player.current_hp == 95);
    assert(inventory.slots[0].quantity == 1);
    assert(combat_register_successful_player_action(
               &combat, &player, &equipment) == COMBAT_RESULT_OK);
    assert(combat.enemy_turn_pending);
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    assert(!combat.enemy_turn_pending);
    assert(combat.enemy_turn_count == 1);
    before_combat = combat;
    before_player = player;
    assert(combat_enemy_turn(&combat, &player, &equipment) ==
           COMBAT_RESULT_INVALID_ACTION);
    assert_combat_equal(&combat, &before_combat);
    assert_player_equal(&player, &before_player);
}

static void test_victory_rewards_and_level_progression(void)
{
    CombatState combat;
    PlayerState player = make_player();
    EquipmentState equipment;
    unsigned int levels_gained = 0;
    CombatState before_combat;
    PlayerState before_player;

    assert(equipment_initialize(&equipment));
    initialize_combat(&combat, ENEMY_MEMORY_PARASITE);
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, &levels_gained) ==
           COMBAT_RESULT_NOT_VICTORY);
    assert(levels_gained == 0);
    kill_enemy(&combat, &player, &equipment);
    player.base_attributes.attack = 10;
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, &levels_gained) ==
           COMBAT_RESULT_OK);
    assert(player.experience == 60);
    assert(player.level == 1);
    assert(levels_gained == 0);
    before_player = player;
    before_combat = combat;
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, NULL) ==
           COMBAT_RESULT_ALREADY_CLAIMED);
    assert_player_equal(&player, &before_player);
    assert_combat_equal(&combat, &before_combat);

    initialize_combat(&combat, ENEMY_CYBERNETIC_LAIN);
    player = make_player();
    kill_enemy(&combat, &player, &equipment);
    player.base_attributes.attack = 10;
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, &levels_gained) ==
           COMBAT_RESULT_OK);
    assert(player.experience == 300);
    assert(player.level == 3);
    assert(levels_gained == 2);
    assert(player.base_attributes.max_hp == 120);
    assert(player.base_attributes.max_energy == 60);
    assert(player.base_attributes.attack == 14);
    assert(player.base_attributes.defense == 7);
    assert(player.current_hp == 120);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player = make_player();
    player.level = combat_max_level();
    player.experience = UINT32_MAX - 10U;
    player.current_hp = 1;
    player.base_attributes.max_hp = INT_MAX - 10;
    player.base_attributes.attack = 1000;
    assert(combat_validate(&combat));
    assert(combat_player_attack(&combat, &player, &equipment) ==
           COMBAT_RESULT_OK);
    before_player = player;
    before_combat = combat;
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, NULL) ==
           COMBAT_RESULT_OVERFLOW);
    assert_player_equal(&player, &before_player);
    assert_combat_equal(&combat, &before_combat);

    initialize_combat(&combat, ENEMY_STATIC_FRAGMENT);
    player = make_player();
    player.base_attributes.max_hp = INT_MAX - 5;
    player.current_hp = 1;
    player.experience = 99;
    kill_enemy(&combat, &player, &equipment);
    player.base_attributes.attack = 10;
    before_player = player;
    before_combat = combat;
    assert(combat_claim_victory_reward(
               &combat, &player, &equipment, NULL) ==
           COMBAT_RESULT_OVERFLOW);
    assert_player_equal(&player, &before_player);
    assert_combat_equal(&combat, &before_combat);
}

int main(void)
{
    test_catalog_and_start();
    test_enemy_turn_pending_contract();
    test_attack_abilities_and_effects();
    test_external_action_registration_and_terminal_states();
    test_item_action_pending_turn_registration();
    test_victory_rewards_and_level_progression();

    puts("Combat tests passed.");
    return 0;
}
