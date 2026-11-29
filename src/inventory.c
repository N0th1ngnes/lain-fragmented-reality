// All functions and structures explained in corrisponding header file !!!

#include <limits.h>

#include "inventory.h"

#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#define NO_BONUSES {0, 0, 0, 0}
#define NO_EFFECTS 0, 0

static const ItemDefinition item_catalog[] = {
    {ITEM_MEDICAL_KIT, "Medical Kit", ITEM_CATEGORY_CONSUMABLE,
     "Restores up to 60 HP.", true, ITEM_MAX_STACK,
     60, 0, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_SMALL_MEDICAL_PACK, "Small Medical Pack",
     ITEM_CATEGORY_CONSUMABLE, "Restores up to 25 HP.", true,
     ITEM_MAX_STACK, 25, 0, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_ENERGY_DRINK, "Energy Drink", ITEM_CATEGORY_CONSUMABLE,
     "Restores up to 30 energy.", true, ITEM_MAX_STACK,
     0, 30, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_DATA_RECOVERY, "Data Recovery", ITEM_CATEGORY_CONSUMABLE,
     "Restores up to 15 HP and 20 energy.", true, ITEM_MAX_STACK,
     15, 20, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_CONSCIOUSNESS_STABILIZER, "Consciousness Stabilizer",
     ITEM_CATEGORY_CONSUMABLE, "Restores up to 45 energy.", true,
     ITEM_MAX_STACK, 0, 45, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_INSULATED_SUIT, "Insulated Suit", ITEM_CATEGORY_EQUIPMENT, "A layered suit that protects against cold signal bleed.", false, 1, NO_EFFECTS, EQUIPMENT_SLOT_BODY, {10, 10, 0, 2}},
    {ITEM_PROTECTIVE_JACKET, "Protective Jacket", ITEM_CATEGORY_EQUIPMENT, "A reinforced jacket that absorbs physical impact.", false, 1, NO_EFFECTS, EQUIPMENT_SLOT_BODY, {25, 0, 0, 3}},
    {ITEM_DIGITAL_AMULET, "Digital Amulet", ITEM_CATEGORY_EQUIPMENT, "A quiet signal anchor that steadies the wearer's focus.", false, 1, NO_EFFECTS, EQUIPMENT_SLOT_ACCESSORY, {0, 15, 1, 0}},
    {ITEM_REINFORCED_GLOVES, "Reinforced Gloves", ITEM_CATEGORY_EQUIPMENT, "Padded gloves designed for handling damaged hardware.", false, 1, NO_EFFECTS, EQUIPMENT_SLOT_HANDS, {0, 0, 3, 1}},
    {ITEM_SIGNAL_SHIELD, "Signal Shield", ITEM_CATEGORY_EQUIPMENT, "A compact shield that filters hostile signal noise.", false, 1, NO_EFFECTS, EQUIPMENT_SLOT_ACCESSORY, {0, 5, 0, 4}},
    {ITEM_MEMORY_FRAGMENT, "Memory Fragment", ITEM_CATEGORY_DATA,
     "A fragment of a memory with its edges erased.", true,
     ITEM_MAX_STACK, NO_EFFECTS, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_DAMAGED_FLOPPY_DISK, "Damaged Floppy Disk",
     ITEM_CATEGORY_DATA,
     "A brittle disk containing several unreadable sectors.", true,
     ITEM_MAX_STACK, NO_EFFECTS, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_UNKNOWN_FILE, "Unknown File", ITEM_CATEGORY_DATA,
     "An unnamed file whose contents resist inspection.", true,
     ITEM_MAX_STACK, NO_EFFECTS, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_ENCRYPTED_MESSAGE, "Encrypted Message", ITEM_CATEGORY_DATA,
     "A message wrapped in a key that has not been found.", true,
     ITEM_MAX_STACK, NO_EFFECTS, EQUIPMENT_SLOT_NONE, NO_BONUSES},
    {ITEM_IDENTITY_FRAGMENT, "Identity Fragment", ITEM_CATEGORY_DATA,
     "A unique shard that seems to remember its owner.", false, 1,
     NO_EFFECTS, EQUIPMENT_SLOT_NONE, NO_BONUSES}};

#undef NO_BONUSES
#undef NO_EFFECTS

static bool item_id_is_valid(ItemId id)
{
    return id > ITEM_NONE && id < ITEM_COUNT;
}

static bool equipment_slot_is_valid(EquipmentSlot slot)
{
    return slot >= EQUIPMENT_SLOT_BODY && slot < EQUIPMENT_SLOT_COUNT;
}

const ItemDefinition *item_get_definition(ItemId id)
{
    if (!item_id_is_valid(id))
    {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_COUNT(item_catalog); ++i)
    {
        if (item_catalog[i].id == id)
        {
            return &item_catalog[i];
        }
    }

    return NULL;
}

const char *item_category_name(ItemCategory category)
{
    switch (category)
    {
    case ITEM_CATEGORY_CONSUMABLE:
        return "Consumable";
    case ITEM_CATEGORY_EQUIPMENT:
        return "Equipment";
    case ITEM_CATEGORY_DATA:
        return "Data / Quest Item";
    default:
        return NULL;
    }
}

const char *equipment_slot_name(EquipmentSlot slot)
{
    switch (slot)
    {
    case EQUIPMENT_SLOT_BODY:
        return "Body";
    case EQUIPMENT_SLOT_ACCESSORY:
        return "Accessory";
    case EQUIPMENT_SLOT_HANDS:
        return "Hands";
    default:
        return NULL;
    }
}

bool item_catalog_validate(void)
{
    bool seen_items[ITEM_COUNT] = {false};

    if (ARRAY_COUNT(item_catalog) != ITEM_COUNT - 1)
    {
        return false;
    }

    for (size_t i = 0; i < ARRAY_COUNT(item_catalog); ++i)
    {
        const ItemDefinition *item = &item_catalog[i];
        const EquipmentBonuses *bonuses = &item->bonuses;

        if (!item_id_is_valid(item->id) || seen_items[item->id] ||
            item->name == NULL || item->name[0] == '\0' ||
            item->description == NULL || item->description[0] == '\0' ||
            item->category < ITEM_CATEGORY_CONSUMABLE ||
            item->category >= ITEM_CATEGORY_COUNT ||
            item->max_stack == 0 || item->max_stack > ITEM_MAX_STACK ||
            (item->stackable && item->max_stack < 2) ||
            (!item->stackable && item->max_stack != 1) ||
            item->hp_restore < 0 || item->energy_restore < 0 ||
            bonuses->max_hp < 0 || bonuses->max_energy < 0 ||
            bonuses->attack < 0 || bonuses->defense < 0)
        {
            return false;
        }
        seen_items[item->id] = true;

        if (item->category == ITEM_CATEGORY_CONSUMABLE)
        {
            if (item->equipment_slot != EQUIPMENT_SLOT_NONE ||
                (item->hp_restore == 0 && item->energy_restore == 0) ||
                bonuses->max_hp != 0 || bonuses->max_energy != 0 ||
                bonuses->attack != 0 || bonuses->defense != 0)
            {
                return false;
            }
        }
        else if (item->category == ITEM_CATEGORY_EQUIPMENT)
        {
            if (item->stackable ||
                !equipment_slot_is_valid(item->equipment_slot) ||
                item->hp_restore != 0 || item->energy_restore != 0 ||
                (bonuses->max_hp == 0 && bonuses->max_energy == 0 &&
                 bonuses->attack == 0 && bonuses->defense == 0))
            {
                return false;
            }
        }
        else if (item->equipment_slot != EQUIPMENT_SLOT_NONE ||
                 item->hp_restore != 0 || item->energy_restore != 0 ||
                 bonuses->max_hp != 0 || bonuses->max_energy != 0 ||
                 bonuses->attack != 0 || bonuses->defense != 0)
        {
            return false;
        }
    }

    for (size_t i = 1; i < ITEM_COUNT; ++i)
    {
        if (!seen_items[i])
        {
            return false;
        }
    }

    return true;
}

bool inventory_initialize(InventoryState *inventory)
{
    if (inventory == NULL)
    {
        return false;
    }

    *inventory = (InventoryState){0};
    return true;
}

bool equipment_initialize(EquipmentState *equipment)
{
    if (equipment == NULL)
    {
        return false;
    }

    *equipment = (EquipmentState){0};
    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i)
    {
        equipment->item_ids[i] = ITEM_NONE;
    }
    return true;
}

bool inventory_validate(const InventoryState *inventory)
{
    if (inventory == NULL ||
        inventory->slot_count > INVENTORY_SLOT_CAPACITY ||
        !item_catalog_validate())
    {
        return false;
    }

    for (size_t i = 0; i < inventory->slot_count; ++i)
    {
        const InventorySlot *slot = &inventory->slots[i];
        const ItemDefinition *item = item_get_definition(slot->item_id);

        if (item == NULL || slot->quantity == 0 ||
            slot->quantity > item->max_stack ||
            (!item->stackable && slot->quantity != 1))
        {
            return false;
        }
    }

    for (size_t i = inventory->slot_count;
         i < INVENTORY_SLOT_CAPACITY; ++i)
    {
        if (inventory->slots[i].item_id != ITEM_NONE ||
            inventory->slots[i].quantity != 0)
        {
            return false;
        }
    }

    return true;
}

bool equipment_validate(const EquipmentState *equipment)
{
    if (equipment == NULL || !item_catalog_validate())
    {
        return false;
    }

    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i)
    {
        ItemId id = equipment->item_ids[i];
        const ItemDefinition *item;

        if (id == ITEM_NONE)
        {
            continue;
        }

        item = item_get_definition(id);
        if (item == NULL || item->category != ITEM_CATEGORY_EQUIPMENT ||
            item->equipment_slot != (EquipmentSlot)i)
        {
            return false;
        }
    }

    return true;
}

InventoryResult inventory_get_quantity(const InventoryState *inventory,
                                       ItemId id, size_t *quantity)
{
    size_t total = 0;

    if (inventory == NULL || quantity == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!inventory_validate(inventory))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }
    if (item_get_definition(id) == NULL)
    {
        return INVENTORY_RESULT_INVALID_ITEM;
    }

    for (size_t i = 0; i < inventory->slot_count; ++i)
    {
        if (inventory->slots[i].item_id == id)
        {
            total += inventory->slots[i].quantity;
        }
    }

    *quantity = total;
    return INVENTORY_RESULT_OK;
}

InventoryResult inventory_get_available_capacity(
    const InventoryState *inventory, size_t *available_slots)
{
    if (inventory == NULL || available_slots == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!inventory_validate(inventory))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }

    *available_slots = INVENTORY_SLOT_CAPACITY - inventory->slot_count;
    return INVENTORY_RESULT_OK;
}

bool inventory_has_item(const InventoryState *inventory, ItemId id)
{
    size_t quantity;

    return inventory_get_quantity(inventory, id, &quantity) ==
               INVENTORY_RESULT_OK &&
           quantity > 0;
}

static size_t smaller_size(size_t left, size_t right)
{
    return left < right ? left : right;
}

InventoryResult inventory_add_item(InventoryState *inventory, ItemId id,
                                   size_t quantity)
{
    const ItemDefinition *item;
    InventoryState candidate;
    size_t available_slots;
    size_t available_quantity;

    if (inventory == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    item = item_get_definition(id);
    if (item == NULL)
    {
        return INVENTORY_RESULT_INVALID_ITEM;
    }
    if (quantity == 0)
    {
        return INVENTORY_RESULT_INVALID_QUANTITY;
    }
    if (!inventory_validate(inventory))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }

    available_slots = INVENTORY_SLOT_CAPACITY - inventory->slot_count;
    if (!item->stackable && quantity > available_slots)
    {
        return INVENTORY_RESULT_FULL;
    }
    if (item->stackable)
    {
        available_quantity = available_slots * item->max_stack;
        for (size_t i = 0; i < inventory->slot_count; ++i)
        {
            const InventorySlot *slot = &inventory->slots[i];

            if (slot->item_id == id)
            {
                available_quantity += item->max_stack - slot->quantity;
            }
        }
        if (quantity > available_quantity)
        {
            return INVENTORY_RESULT_FULL;
        }
    }

    candidate = *inventory;
    while (quantity > 0)
    {
        size_t matching_slot = candidate.slot_count;

        if (item->stackable)
        {
            for (size_t i = 0; i < candidate.slot_count; ++i)
            {
                if (candidate.slots[i].item_id == id &&
                    candidate.slots[i].quantity < item->max_stack)
                {
                    matching_slot = i;
                    break;
                }
            }
        }

        if (matching_slot < candidate.slot_count)
        {
            size_t room = item->max_stack -
                          candidate.slots[matching_slot].quantity;
            size_t added = smaller_size(quantity, room);

            candidate.slots[matching_slot].quantity += added;
            quantity -= added;
        }
        else
        {
            size_t added = item->stackable
                               ? smaller_size(quantity, item->max_stack)
                               : 1;

            if (candidate.slot_count >= INVENTORY_SLOT_CAPACITY)
            {
                return INVENTORY_RESULT_FULL;
            }
            candidate.slots[candidate.slot_count++] =
                (InventorySlot){id, added};
            quantity -= added;
        }
    }

    *inventory = candidate;
    return INVENTORY_RESULT_OK;
}

InventoryResult inventory_remove_item(InventoryState *inventory, ItemId id,
                                      size_t quantity)
{
    InventoryState candidate;
    size_t available_quantity;
    InventoryResult result;

    if (inventory == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (item_get_definition(id) == NULL)
    {
        return INVENTORY_RESULT_INVALID_ITEM;
    }
    if (quantity == 0)
    {
        return INVENTORY_RESULT_INVALID_QUANTITY;
    }
    result = inventory_get_quantity(inventory, id, &available_quantity);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    if (quantity > available_quantity)
    {
        return INVENTORY_RESULT_INSUFFICIENT_QUANTITY;
    }

    candidate = *inventory;
    for (size_t i = 0; i < candidate.slot_count && quantity > 0;)
    {
        InventorySlot *slot = &candidate.slots[i];

        if (slot->item_id != id)
        {
            ++i;
            continue;
        }

        {
            size_t removed = smaller_size(quantity, slot->quantity);

            slot->quantity -= removed;
            quantity -= removed;
        }

        if (slot->quantity == 0)
        {
            for (size_t j = i; j + 1 < candidate.slot_count; ++j)
            {
                candidate.slots[j] = candidate.slots[j + 1];
            }
            --candidate.slot_count;
            candidate.slots[candidate.slot_count] =
                (InventorySlot){ITEM_NONE, 0};
        }
        else
        {
            ++i;
        }
    }

    *inventory = candidate;
    return INVENTORY_RESULT_OK;
}

static bool add_bonus(int base, int bonus, int *effective)
{
    if (base < 0 || bonus < 0 || base > INT_MAX - bonus)
    {
        return false;
    }

    *effective = base + bonus;
    return true;
}

static InventoryResult calculate_effective_attributes_unchecked(
    const PlayerState *player, const EquipmentState *equipment,
    EffectiveAttributes *attributes)
{
    EffectiveAttributes result;

    if (player == NULL || equipment == NULL || attributes == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!equipment_validate(equipment) ||
        player->base_attributes.max_hp <= 0 ||
        player->base_attributes.max_energy <= 0 ||
        player->base_attributes.attack < 0 ||
        player->base_attributes.defense < 0 ||
        player->current_hp < 0 || player->current_energy < 0)
    {
        return INVENTORY_RESULT_INVALID_PLAYER;
    }

    result = player->base_attributes;
    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i)
    {
        const ItemDefinition *item =
            item_get_definition(equipment->item_ids[i]);
        const EquipmentBonuses *bonuses;

        if (item == NULL)
        {
            continue;
        }
        bonuses = &item->bonuses;
        if (!add_bonus(result.max_hp, bonuses->max_hp, &result.max_hp) ||
            !add_bonus(result.max_energy, bonuses->max_energy,
                       &result.max_energy) ||
            !add_bonus(result.attack, bonuses->attack, &result.attack) ||
            !add_bonus(result.defense, bonuses->defense, &result.defense))
        {
            return INVENTORY_RESULT_ATTRIBUTE_OVERFLOW;
        }
    }

    *attributes = result;
    return INVENTORY_RESULT_OK;
}

InventoryResult inventory_calculate_effective_attributes(
    const PlayerState *player, const EquipmentState *equipment,
    EffectiveAttributes *attributes)
{
    InventoryResult result = calculate_effective_attributes_unchecked(
        player, equipment, attributes);

    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    if (player->current_hp > attributes->max_hp ||
        player->current_energy > attributes->max_energy)
    {
        return INVENTORY_RESULT_INVALID_PLAYER;
    }

    return INVENTORY_RESULT_OK;
}

static int restore_value(int current, int maximum, int amount)
{
    int remaining = maximum - current;

    return amount >= remaining ? maximum : current + amount;
}

InventoryResult inventory_use_consumable(InventoryState *inventory,
                                         const EquipmentState *equipment,
                                         PlayerState *player, ItemId id)
{
    const ItemDefinition *item;
    EffectiveAttributes effective;
    InventoryState candidate_inventory;
    PlayerState candidate_player;
    InventoryResult result;
    bool can_restore_hp;
    bool can_restore_energy;

    if (inventory == NULL || equipment == NULL || player == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    item = item_get_definition(id);
    if (item == NULL)
    {
        return INVENTORY_RESULT_INVALID_ITEM;
    }
    if (item->category != ITEM_CATEGORY_CONSUMABLE)
    {
        return INVENTORY_RESULT_NOT_CONSUMABLE;
    }
    if (!inventory_validate(inventory) || !equipment_validate(equipment))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }

    result = inventory_calculate_effective_attributes(
        player, equipment, &effective);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    if (!inventory_has_item(inventory, id))
    {
        return INVENTORY_RESULT_ITEM_NOT_FOUND;
    }

    can_restore_hp =
        item->hp_restore > 0 && player->current_hp < effective.max_hp;
    can_restore_energy =
        item->energy_restore > 0 &&
        player->current_energy < effective.max_energy;
    if (!can_restore_hp && !can_restore_energy)
    {
        return INVENTORY_RESULT_EFFECT_NOT_APPLICABLE;
    }

    candidate_inventory = *inventory;
    candidate_player = *player;
    if (can_restore_hp)
    {
        candidate_player.current_hp = restore_value(
            player->current_hp, effective.max_hp, item->hp_restore);
    }
    if (can_restore_energy)
    {
        candidate_player.current_energy = restore_value(
            player->current_energy, effective.max_energy,
            item->energy_restore);
    }

    result = inventory_remove_item(&candidate_inventory, id, 1);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }

    *inventory = candidate_inventory;
    *player = candidate_player;
    return INVENTORY_RESULT_OK;
}

static void clamp_player_resources(PlayerState *player,
                                   const EffectiveAttributes *effective)
{
    if (player->current_hp > effective->max_hp)
    {
        player->current_hp = effective->max_hp;
    }
    if (player->current_energy > effective->max_energy)
    {
        player->current_energy = effective->max_energy;
    }
}

InventoryResult inventory_equip_item(InventoryState *inventory,
                                     EquipmentState *equipment,
                                     PlayerState *player, ItemId id)
{
    const ItemDefinition *item;
    EffectiveAttributes effective;
    InventoryState candidate_inventory;
    EquipmentState candidate_equipment;
    PlayerState candidate_player;
    InventoryResult result;
    EquipmentSlot slot;
    ItemId replaced_id;

    if (inventory == NULL || equipment == NULL || player == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!inventory_validate(inventory) || !equipment_validate(equipment))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }
    result = inventory_calculate_effective_attributes(
        player, equipment, &effective);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }

    item = item_get_definition(id);
    if (item == NULL)
    {
        return INVENTORY_RESULT_INVALID_ITEM;
    }
    if (item->category != ITEM_CATEGORY_EQUIPMENT)
    {
        return INVENTORY_RESULT_NOT_EQUIPMENT;
    }
    slot = item->equipment_slot;
    if (!equipment_slot_is_valid(slot))
    {
        return INVENTORY_RESULT_INVALID_ITEM;
    }
    if (equipment->item_ids[slot] == id)
    {
        return INVENTORY_RESULT_ALREADY_EQUIPPED;
    }
    if (!inventory_has_item(inventory, id))
    {
        return INVENTORY_RESULT_ITEM_NOT_FOUND;
    }

    candidate_inventory = *inventory;
    candidate_equipment = *equipment;
    candidate_player = *player;
    replaced_id = candidate_equipment.item_ids[slot];

    result = inventory_remove_item(&candidate_inventory, id, 1);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    if (replaced_id != ITEM_NONE)
    {
        result = inventory_add_item(&candidate_inventory, replaced_id, 1);
        if (result != INVENTORY_RESULT_OK)
        {
            return result;
        }
    }
    candidate_equipment.item_ids[slot] = id;

    result = calculate_effective_attributes_unchecked(
        &candidate_player, &candidate_equipment, &effective);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    clamp_player_resources(&candidate_player, &effective);
    result = inventory_calculate_effective_attributes(
        &candidate_player, &candidate_equipment, &effective);
    if (result != INVENTORY_RESULT_OK ||
        !inventory_validate(&candidate_inventory) ||
        !equipment_validate(&candidate_equipment))
    {
        return result == INVENTORY_RESULT_OK
                   ? INVENTORY_RESULT_INVALID_STATE
                   : result;
    }

    *inventory = candidate_inventory;
    *equipment = candidate_equipment;
    *player = candidate_player;
    return INVENTORY_RESULT_OK;
}

InventoryResult inventory_unequip_item(InventoryState *inventory,
                                       EquipmentState *equipment,
                                       PlayerState *player,
                                       EquipmentSlot slot)
{
    EffectiveAttributes effective;
    InventoryState candidate_inventory;
    EquipmentState candidate_equipment;
    PlayerState candidate_player;
    InventoryResult result;
    ItemId id;

    if (inventory == NULL || equipment == NULL || player == NULL)
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!equipment_slot_is_valid(slot))
    {
        return INVENTORY_RESULT_INVALID_ARGUMENT;
    }
    if (!inventory_validate(inventory) || !equipment_validate(equipment))
    {
        return INVENTORY_RESULT_INVALID_STATE;
    }
    result = inventory_calculate_effective_attributes(
        player, equipment, &effective);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }

    id = equipment->item_ids[slot];
    if (id == ITEM_NONE)
    {
        return INVENTORY_RESULT_NO_EQUIPMENT;
    }

    candidate_inventory = *inventory;
    candidate_equipment = *equipment;
    candidate_player = *player;
    result = inventory_add_item(&candidate_inventory, id, 1);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    candidate_equipment.item_ids[slot] = ITEM_NONE;

    result = calculate_effective_attributes_unchecked(
        &candidate_player, &candidate_equipment, &effective);
    if (result != INVENTORY_RESULT_OK)
    {
        return result;
    }
    clamp_player_resources(&candidate_player, &effective);
    result = inventory_calculate_effective_attributes(
        &candidate_player, &candidate_equipment, &effective);
    if (result != INVENTORY_RESULT_OK ||
        !inventory_validate(&candidate_inventory) ||
        !equipment_validate(&candidate_equipment))
    {
        return result == INVENTORY_RESULT_OK
                   ? INVENTORY_RESULT_INVALID_STATE
                   : result;
    }

    *inventory = candidate_inventory;
    *equipment = candidate_equipment;
    *player = candidate_player;
    return INVENTORY_RESULT_OK;
}

#undef ARRAY_COUNT
