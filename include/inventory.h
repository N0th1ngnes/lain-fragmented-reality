#ifndef LAIN_INVENTORY_H
#define LAIN_INVENTORY_H

#include <stdbool.h>

#include "game_types.h"

// equipment stats

typedef struct
{
    int max_hp;
    int max_energy;
    int attack;
    int defense;
} EquipmentBonuses;

// whole item definition

typedef struct
{
    ItemId id;
    const char *name;
    ItemCategory category;
    const char *description;
    bool stackable;
    size_t max_stack;
    int hp_restore;
    int energy_restore;
    EquipmentSlot equipment_slot;
    EquipmentBonuses bonuses;
} ItemDefinition;

// when you interact with items in inventory, you get those messages

typedef enum
{
    INVENTORY_RESULT_OK,
    INVENTORY_RESULT_INVALID_ARGUMENT,
    INVENTORY_RESULT_INVALID_STATE,
    INVENTORY_RESULT_INVALID_ITEM,
    INVENTORY_RESULT_INVALID_QUANTITY,
    INVENTORY_RESULT_FULL,
    INVENTORY_RESULT_INSUFFICIENT_QUANTITY,
    INVENTORY_RESULT_ITEM_NOT_FOUND,
    INVENTORY_RESULT_NOT_CONSUMABLE,
    INVENTORY_RESULT_NOT_EQUIPMENT,
    INVENTORY_RESULT_ALREADY_EQUIPPED,
    INVENTORY_RESULT_NO_EQUIPMENT,
    INVENTORY_RESULT_EFFECT_NOT_APPLICABLE,
    INVENTORY_RESULT_INVALID_PLAYER,
    INVENTORY_RESULT_ATTRIBUTE_OVERFLOW
} InventoryResult;

// for managing items

const ItemDefinition *item_get_definition(ItemId id);
const char *item_category_name(ItemCategory category);
const char *equipment_slot_name(EquipmentSlot slot);
bool item_catalog_validate(void);

bool inventory_initialize(InventoryState *inventory);
bool equipment_initialize(EquipmentState *equipment);
bool inventory_validate(const InventoryState *inventory);
bool equipment_validate(const EquipmentState *equipment);
InventoryResult inventory_add_item(InventoryState *inventory, ItemId id,
                                   size_t quantity);
InventoryResult inventory_remove_item(InventoryState *inventory, ItemId id,
                                      size_t quantity);
InventoryResult inventory_get_quantity(const InventoryState *inventory,
                                       ItemId id, size_t *quantity);
InventoryResult inventory_get_available_capacity(
    const InventoryState *inventory, size_t *available_slots);
bool inventory_has_item(const InventoryState *inventory, ItemId id);
InventoryResult inventory_calculate_effective_attributes(
    const PlayerState *player, const EquipmentState *equipment,
    EffectiveAttributes *attributes);
InventoryResult inventory_use_consumable(InventoryState *inventory,
                                         const EquipmentState *equipment,
                                         PlayerState *player, ItemId id);
InventoryResult inventory_equip_item(InventoryState *inventory,
                                     EquipmentState *equipment,
                                     PlayerState *player, ItemId id);
InventoryResult inventory_unequip_item(InventoryState *inventory,
                                       EquipmentState *equipment,
                                       PlayerState *player,
                                       EquipmentSlot slot);

#endif
