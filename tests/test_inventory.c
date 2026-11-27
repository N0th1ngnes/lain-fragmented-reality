#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "inventory.h"

static PlayerState make_player(void)
{
    return (PlayerState){
        .name = "Test",
        .base_attributes = {100, 50, 10, 5},
        .current_hp = 40,
        .current_energy = 10
    };
}

static void initialize_states(InventoryState *inventory,
                              EquipmentState *equipment)
{
    assert(inventory_initialize(inventory));
    assert(equipment_initialize(equipment));
}

static void assert_inventory_equal(const InventoryState *left,
                                   const InventoryState *right)
{
    assert(left->slot_count == right->slot_count);
    for (size_t i = 0; i < INVENTORY_SLOT_CAPACITY; ++i) {
        assert(left->slots[i].item_id == right->slots[i].item_id);
        assert(left->slots[i].quantity == right->slots[i].quantity);
    }
}

static void assert_equipment_equal(const EquipmentState *left,
                                   const EquipmentState *right)
{
    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i) {
        assert(left->item_ids[i] == right->item_ids[i]);
    }
}

static void assert_player_equal(const PlayerState *left,
                                const PlayerState *right)
{
    assert(strcmp(left->name, right->name) == 0);
    assert(left->base_attributes.max_hp == right->base_attributes.max_hp);
    assert(left->base_attributes.max_energy ==
           right->base_attributes.max_energy);
    assert(left->base_attributes.attack == right->base_attributes.attack);
    assert(left->base_attributes.defense == right->base_attributes.defense);
    assert(left->current_hp == right->current_hp);
    assert(left->current_energy == right->current_energy);
}

static void assert_quantity(const InventoryState *inventory, ItemId id,
                            size_t expected)
{
    size_t quantity = 0;

    assert(inventory_get_quantity(inventory, id, &quantity) ==
           INVENTORY_RESULT_OK);
    assert(quantity == expected);
}

static void test_catalog(void)
{
    size_t categories[ITEM_CATEGORY_COUNT] = {0};

    assert(item_catalog_validate());
    for (int id = 1; id < ITEM_COUNT; ++id) {
        const ItemDefinition *item =
            item_get_definition((ItemId)id);

        assert(item != NULL);
        assert(item->id == (ItemId)id);
        ++categories[item->category];
    }

    assert(categories[ITEM_CATEGORY_CONSUMABLE] == 5);
    assert(categories[ITEM_CATEGORY_EQUIPMENT] == 5);
    assert(categories[ITEM_CATEGORY_DATA] == 5);
    assert(item_get_definition(ITEM_NONE) == NULL);
    assert(item_get_definition((ItemId)ITEM_COUNT) == NULL);
}

static void test_inventory_operations(void)
{
    InventoryState inventory;
    InventoryState before;
    EquipmentState equipment;
    size_t quantity;
    size_t available;

    initialize_states(&inventory, &equipment);
    assert(inventory_validate(&inventory));

    assert(inventory_add_item(&inventory, ITEM_MEDICAL_KIT, 100) ==
           INVENTORY_RESULT_OK);
    assert(inventory.slot_count == 2);
    assert(inventory.slots[0].quantity == ITEM_MAX_STACK);
    assert(inventory.slots[1].quantity == 1);
    assert_quantity(&inventory, ITEM_MEDICAL_KIT, 100);
    assert(inventory_has_item(&inventory, ITEM_MEDICAL_KIT));
    assert(inventory_get_available_capacity(&inventory, &available) ==
           INVENTORY_RESULT_OK);
    assert(available == INVENTORY_SLOT_CAPACITY - 2);

    before = inventory;
    assert(inventory_add_item(&inventory, (ItemId)ITEM_COUNT, 1) ==
           INVENTORY_RESULT_INVALID_ITEM);
    assert_inventory_equal(&inventory, &before);
    assert(inventory_add_item(&inventory, ITEM_MEDICAL_KIT, 0) ==
           INVENTORY_RESULT_INVALID_QUANTITY);
    assert_inventory_equal(&inventory, &before);
    assert(inventory_remove_item(&inventory, ITEM_MEDICAL_KIT, 101) ==
           INVENTORY_RESULT_INSUFFICIENT_QUANTITY);
    assert_inventory_equal(&inventory, &before);

    assert(inventory_remove_item(&inventory, ITEM_MEDICAL_KIT, 99) ==
           INVENTORY_RESULT_OK);
    assert_quantity(&inventory, ITEM_MEDICAL_KIT, 1);
    assert(inventory.slot_count == 1);
    assert(inventory_remove_item(&inventory, ITEM_MEDICAL_KIT, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory.slot_count == 0);
    assert(inventory_get_quantity(&inventory, ITEM_MEDICAL_KIT, &quantity) ==
           INVENTORY_RESULT_OK);
    assert(quantity == 0);

    assert(inventory_add_item(&inventory, ITEM_IDENTITY_FRAGMENT, 2) ==
           INVENTORY_RESULT_OK);
    assert(inventory.slot_count == 2);
    assert(inventory.slots[0].quantity == 1);
    assert(inventory.slots[1].quantity == 1);

    assert(inventory_initialize(&inventory));
    assert(inventory_add_item(&inventory, ITEM_IDENTITY_FRAGMENT,
                              INVENTORY_SLOT_CAPACITY) ==
           INVENTORY_RESULT_OK);
    assert(inventory_get_available_capacity(&inventory, &available) ==
           INVENTORY_RESULT_OK);
    assert(available == 0);
    before = inventory;
    assert(inventory_add_item(&inventory, ITEM_ENERGY_DRINK, 1) ==
           INVENTORY_RESULT_FULL);
    assert_inventory_equal(&inventory, &before);
    assert(inventory_remove_item(&inventory, ITEM_IDENTITY_FRAGMENT,
                                 INVENTORY_SLOT_CAPACITY + 1) ==
           INVENTORY_RESULT_INSUFFICIENT_QUANTITY);
    assert_inventory_equal(&inventory, &before);

    assert(inventory_initialize(&inventory));
    inventory.slot_count = INVENTORY_SLOT_CAPACITY + 1;
    assert(!inventory_validate(&inventory));
    assert(inventory_add_item(&inventory, ITEM_MEDICAL_KIT, 1) ==
           INVENTORY_RESULT_INVALID_STATE);

    assert(inventory_initialize(&inventory));
    inventory.slots[0] = (InventorySlot){(ItemId)ITEM_COUNT, 1};
    inventory.slot_count = 1;
    assert(!inventory_validate(&inventory));
    assert(inventory_remove_item(&inventory, ITEM_MEDICAL_KIT, 1) ==
           INVENTORY_RESULT_INVALID_STATE);

    assert(inventory_initialize(&inventory));
    inventory.slots[0] = (InventorySlot){ITEM_MEDICAL_KIT, 0};
    inventory.slot_count = 1;
    assert(!inventory_validate(&inventory));

    assert(inventory_initialize(&inventory));
    inventory.slots[0] =
        (InventorySlot){ITEM_MEDICAL_KIT, ITEM_MAX_STACK + 1};
    inventory.slot_count = 1;
    assert(!inventory_validate(&inventory));

    assert(inventory_initialize(&inventory));
    inventory.slots[0] = (InventorySlot){ITEM_IDENTITY_FRAGMENT, 2};
    inventory.slot_count = 1;
    assert(!inventory_validate(&inventory));

    assert(inventory_initialize(&inventory));
    inventory.slots[1] = (InventorySlot){ITEM_MEDICAL_KIT, 1};
    assert(!inventory_validate(&inventory));
}

static void test_consumables(void)
{
    InventoryState inventory;
    EquipmentState equipment;
    PlayerState player = make_player();
    InventoryState before_inventory;
    PlayerState before_player;

    initialize_states(&inventory, &equipment);
    assert(inventory_add_item(&inventory, ITEM_MEDICAL_KIT, 1) ==
           INVENTORY_RESULT_OK);
    player.current_hp = 90;
    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_MEDICAL_KIT) ==
           INVENTORY_RESULT_OK);
    assert(player.current_hp == 100);
    assert_quantity(&inventory, ITEM_MEDICAL_KIT, 0);

    assert(inventory_add_item(&inventory, ITEM_ENERGY_DRINK, 1) ==
           INVENTORY_RESULT_OK);
    player.current_energy = 45;
    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_ENERGY_DRINK) ==
           INVENTORY_RESULT_OK);
    assert(player.current_energy == 50);
    assert_quantity(&inventory, ITEM_ENERGY_DRINK, 0);

    assert(inventory_add_item(&inventory, ITEM_DATA_RECOVERY, 1) ==
           INVENTORY_RESULT_OK);
    player.current_hp = 95;
    player.current_energy = 48;
    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_DATA_RECOVERY) ==
           INVENTORY_RESULT_OK);
    assert(player.current_hp == 100);
    assert(player.current_energy == 50);

    assert(inventory_add_item(&inventory, ITEM_INSULATED_SUIT, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory_add_item(&inventory, ITEM_MEDICAL_KIT, 1) ==
           INVENTORY_RESULT_OK);
    before_inventory = inventory;
    before_player = player;
    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_INSULATED_SUIT) ==
           INVENTORY_RESULT_NOT_CONSUMABLE);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_player_equal(&player, &before_player);

    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_MEDICAL_KIT) ==
           INVENTORY_RESULT_EFFECT_NOT_APPLICABLE);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_player_equal(&player, &before_player);

    player.current_hp = 80;
    before_player = player;
    before_inventory = inventory;
    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_SMALL_MEDICAL_PACK) ==
           INVENTORY_RESULT_ITEM_NOT_FOUND);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_player_equal(&player, &before_player);

    player.current_hp = 101;
    before_player = player;
    before_inventory = inventory;
    assert(inventory_use_consumable(&inventory, &equipment, &player,
                                    ITEM_MEDICAL_KIT) ==
           INVENTORY_RESULT_INVALID_PLAYER);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_player_equal(&player, &before_player);
}

static void test_equipment_operations(void)
{
    InventoryState inventory;
    EquipmentState equipment;
    PlayerState player = make_player();
    EffectiveAttributes effective;
    InventoryState before_inventory;
    EquipmentState before_equipment;
    PlayerState before_player;

    initialize_states(&inventory, &equipment);
    assert(inventory_add_item(&inventory, ITEM_INSULATED_SUIT, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory_add_item(&inventory, ITEM_PROTECTIVE_JACKET, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory_add_item(&inventory, ITEM_DIGITAL_AMULET, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory_add_item(&inventory, ITEM_REINFORCED_GLOVES, 1) ==
           INVENTORY_RESULT_OK);

    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_INSULATED_SUIT) ==
           INVENTORY_RESULT_OK);
    assert(equipment.item_ids[EQUIPMENT_SLOT_BODY] == ITEM_INSULATED_SUIT);
    assert_quantity(&inventory, ITEM_INSULATED_SUIT, 0);
    assert(inventory_calculate_effective_attributes(
               &player, &equipment, &effective) == INVENTORY_RESULT_OK);
    assert(effective.max_hp == 110);
    assert(effective.max_energy == 60);
    assert(effective.defense == 7);

    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_INSULATED_SUIT) ==
           INVENTORY_RESULT_ALREADY_EQUIPPED);
    assert(inventory_calculate_effective_attributes(
               &player, &equipment, &effective) == INVENTORY_RESULT_OK);
    assert(effective.max_hp == 110);

    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_PROTECTIVE_JACKET) ==
           INVENTORY_RESULT_OK);
    assert(equipment.item_ids[EQUIPMENT_SLOT_BODY] ==
           ITEM_PROTECTIVE_JACKET);
    assert_quantity(&inventory, ITEM_INSULATED_SUIT, 1);
    assert_quantity(&inventory, ITEM_PROTECTIVE_JACKET, 0);
    assert(inventory_calculate_effective_attributes(
               &player, &equipment, &effective) == INVENTORY_RESULT_OK);
    assert(effective.max_hp == 125);
    assert(effective.max_energy == 50);
    assert(effective.defense == 8);

    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_DIGITAL_AMULET) ==
           INVENTORY_RESULT_OK);
    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_REINFORCED_GLOVES) ==
           INVENTORY_RESULT_OK);
    assert(inventory_calculate_effective_attributes(
               &player, &equipment, &effective) == INVENTORY_RESULT_OK);
    assert(effective.max_hp == 125);
    assert(effective.max_energy == 65);
    assert(effective.attack == 14);
    assert(effective.defense == 9);

    player.current_hp = 120;
    assert(inventory_unequip_item(&inventory, &equipment, &player,
                                  EQUIPMENT_SLOT_BODY) ==
           INVENTORY_RESULT_OK);
    assert(equipment.item_ids[EQUIPMENT_SLOT_BODY] == ITEM_NONE);
    assert(player.current_hp == 100);
    assert_quantity(&inventory, ITEM_PROTECTIVE_JACKET, 1);

    before_inventory = inventory;
    before_equipment = equipment;
    before_player = player;
    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_MEDICAL_KIT) ==
           INVENTORY_RESULT_NOT_EQUIPMENT);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_equipment_equal(&equipment, &before_equipment);
    assert_player_equal(&player, &before_player);
    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_SIGNAL_SHIELD) ==
           INVENTORY_RESULT_ITEM_NOT_FOUND);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_equipment_equal(&equipment, &before_equipment);
    assert_player_equal(&player, &before_player);

    assert(inventory_unequip_item(&inventory, &equipment, &player,
                                  (EquipmentSlot)-1) ==
           INVENTORY_RESULT_INVALID_ARGUMENT);

    equipment.item_ids[EQUIPMENT_SLOT_HANDS] = ITEM_DIGITAL_AMULET;
    assert(!equipment_validate(&equipment));
}

static void test_full_inventory_equipment_transactions(void)
{
    InventoryState inventory;
    EquipmentState equipment;
    PlayerState player = make_player();
    InventoryState before_inventory;
    EquipmentState before_equipment;
    PlayerState before_player;

    initialize_states(&inventory, &equipment);
    equipment.item_ids[EQUIPMENT_SLOT_BODY] = ITEM_PROTECTIVE_JACKET;
    assert(inventory_add_item(&inventory, ITEM_IDENTITY_FRAGMENT,
                              INVENTORY_SLOT_CAPACITY - 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory_add_item(&inventory, ITEM_INSULATED_SUIT, 1) ==
           INVENTORY_RESULT_OK);
    assert(inventory.slot_count == INVENTORY_SLOT_CAPACITY);

    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_INSULATED_SUIT) ==
           INVENTORY_RESULT_OK);
    assert(equipment.item_ids[EQUIPMENT_SLOT_BODY] == ITEM_INSULATED_SUIT);
    assert(inventory.slot_count == INVENTORY_SLOT_CAPACITY);
    assert_quantity(&inventory, ITEM_INSULATED_SUIT, 0);
    assert_quantity(&inventory, ITEM_PROTECTIVE_JACKET, 1);
    assert_quantity(&inventory, ITEM_IDENTITY_FRAGMENT,
                    INVENTORY_SLOT_CAPACITY - 1);

    before_inventory = inventory;
    before_equipment = equipment;
    before_player = player;
    assert(inventory_unequip_item(&inventory, &equipment, &player,
                                  EQUIPMENT_SLOT_BODY) ==
           INVENTORY_RESULT_FULL);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_equipment_equal(&equipment, &before_equipment);
    assert_player_equal(&player, &before_player);
}

static void test_equipment_attribute_overflow_is_atomic(void)
{
    InventoryState inventory;
    EquipmentState equipment;
    PlayerState player = make_player();
    InventoryState before_inventory;
    EquipmentState before_equipment;
    PlayerState before_player;

    initialize_states(&inventory, &equipment);
    player.base_attributes.attack = INT_MAX;
    assert(inventory_add_item(&inventory, ITEM_REINFORCED_GLOVES, 1) ==
           INVENTORY_RESULT_OK);

    before_inventory = inventory;
    before_equipment = equipment;
    before_player = player;
    assert(inventory_equip_item(&inventory, &equipment, &player,
                                ITEM_REINFORCED_GLOVES) ==
           INVENTORY_RESULT_ATTRIBUTE_OVERFLOW);
    assert_inventory_equal(&inventory, &before_inventory);
    assert_equipment_equal(&equipment, &before_equipment);
    assert_player_equal(&player, &before_player);
}

int main(void)
{
    test_catalog();
    test_inventory_operations();
    test_consumables();
    test_equipment_operations();
    test_full_inventory_equipment_transactions();
    test_equipment_attribute_overflow_is_atomic();

    puts("Inventory tests passed.");
    return 0;
}
