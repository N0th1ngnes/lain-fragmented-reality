// All functions and structures explained in corrisponding header file !!!

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "save.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "combat.h"
#include "inventory.h"
#include "story.h"
#include "world.h"

#define SAVE_LINE_SIZE 512

static bool active_combat(const GameState *game)
{
    return game != NULL &&
           game->combat.outcome == COMBAT_OUTCOME_ACTIVE;
}

static bool persistent_is_valid(const PersistentState *persistent)
{
    if (persistent == NULL ||
        persistent->player.name[0] == '\0' ||
        !world_state_validate(&persistent->world) ||
        !inventory_validate(&persistent->inventory) ||
        !equipment_validate(&persistent->equipment) ||
        !combat_validate_player_state(&persistent->player,
                                      &persistent->equipment) ||
        !story_validate(&persistent->narrative))
    {
        return false;
    }

    for (size_t i = 0; i < PLAYER_NAME_CAPACITY; ++i)
    {
        unsigned char ch =
            (unsigned char)persistent->player.name[i];

        if (ch == '\0')
        {
            break;
        }
        if (ch < 32 || ch == 127)
        {
            return false;
        }
        if (i + 1 == PLAYER_NAME_CAPACITY &&
            persistent->player.name[i] != '\0')
        {
            return false;
        }
    }
    return true;
}

static void strip_line_ending(char *line)
{
    size_t length = strlen(line);

    while (length > 0 &&
           (line[length - 1] == '\n' ||
            line[length - 1] == '\r'))
    {
        line[--length] = '\0';
    }
}

static bool parse_signed(const char *text, long minimum, long maximum,
                         long *value)
{
    char *end;
    long parsed;

    if (text == NULL || value == NULL || text[0] == '\0')
    {
        return false;
    }

    errno = 0;
    end = NULL;
    parsed = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0')
    {
        return false;
    }
    if (parsed < minimum || parsed > maximum)
    {
        return false;
    }
    *value = parsed;
    return true;
}

static bool parse_unsigned64(const char *text, uint64_t maximum,
                             uint64_t *value)
{
    char *end;
    unsigned long long parsed;

    if (text == NULL || value == NULL || text[0] == '\0' ||
        text[0] == '-')
    {
        return false;
    }

    errno = 0;
    end = NULL;
    parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0')
    {
        return false;
    }
    if (parsed > maximum)
    {
        return false;
    }
    *value = (uint64_t)parsed;
    return true;
}

static bool parse_bool(const char *text, bool *value)
{
    if (strcmp(text, "0") == 0)
    {
        *value = false;
        return true;
    }
    if (strcmp(text, "1") == 0)
    {
        *value = true;
        return true;
    }
    return false;
}

typedef struct
{
    bool signature;
    bool version;
    bool player_name;
    bool player_current_hp;
    bool player_current_energy;
    bool player_level;
    bool player_experience;
    bool base_max_hp;
    bool base_max_energy;
    bool base_attack;
    bool base_defense;
    bool map_id;
    bool position_x;
    bool position_y;
    bool inventory_slot_count;
    bool equipment_body;
    bool equipment_accessory;
    bool equipment_hands;
    bool instability;
    bool story_flags;
    bool known_facts;
    bool triggered_events[WORLD_EVENT_COUNT];
    bool discovered_objects[WORLD_OBJECT_COUNT];
    bool interacted_objects[WORLD_OBJECT_COUNT];
    bool inventory_slot_items[INVENTORY_SLOT_CAPACITY];
    bool inventory_slot_quantities[INVENTORY_SLOT_CAPACITY];
    bool quest_status[QUEST_COUNT];
    bool quest_stage[QUEST_COUNT];
    bool quest_reward[QUEST_COUNT];
} ParsedFields;

static void initialize_save_data(SaveData *save)
{
    *save = (SaveData){0};
    save->persistent.player.level = 1;
}

static bool parse_inventory_key(const char *key, const char *value,
                                SaveData *save, ParsedFields *fields)
{
    char prefix[64];

    for (size_t i = 0; i < INVENTORY_SLOT_CAPACITY; ++i)
    {
        long number;

        (void)snprintf(prefix, sizeof(prefix), "INVENTORY_SLOT_%zu_ITEM",
                       i);
        if (strcmp(key, prefix) == 0)
        {
            if (fields->inventory_slot_items[i])
            {
                return false;
            }
            if (!parse_signed(value, ITEM_NONE, ITEM_COUNT - 1, &number))
            {
                return false;
            }
            if (number != ITEM_NONE &&
                item_get_definition((ItemId)number) == NULL)
            {
                return false;
            }
            save->persistent.inventory.slots[i].item_id = (ItemId)number;
            fields->inventory_slot_items[i] = true;
            return true;
        }

        (void)snprintf(prefix, sizeof(prefix),
                       "INVENTORY_SLOT_%zu_QUANTITY", i);
        if (strcmp(key, prefix) == 0)
        {
            if (fields->inventory_slot_quantities[i])
            {
                return false;
            }
            if (!parse_signed(value, 0, ITEM_MAX_STACK, &number))
            {
                return false;
            }
            save->persistent.inventory.slots[i].quantity =
                (size_t)number;
            fields->inventory_slot_quantities[i] = true;
            return true;
        }
    }
    return false;
}

static SaveResult parse_save_file(FILE *file, SaveData *save)
{
    char line[SAVE_LINE_SIZE];
    ParsedFields fields = {0};
    size_t line_number = 0;

    initialize_save_data(save);

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char *equals;
        char *key;
        char *value;
        bool recognized = true;

        ++line_number;
        if (strchr(line, '\n') == NULL &&
            !feof(file))
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
        strip_line_ending(line);
        if (line[0] == '\0')
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
        equals = strchr(line, '=');
        if (equals == NULL || equals == line || equals[1] == '\0')
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
        *equals = '\0';
        key = line;
        value = equals + 1;

        if (strcmp(key, "SIGNATURE") == 0)
        {
            if (fields.signature ||
                strcmp(value, SAVE_FORMAT_SIGNATURE) != 0)
            {
                return strcmp(value, SAVE_FORMAT_SIGNATURE) == 0
                           ? SAVE_RESULT_MALFORMED_SAVE
                           : SAVE_RESULT_VALIDATION_FAILED;
            }
            fields.signature = true;
        }
        else if (strcmp(key, "VERSION") == 0)
        {
            long version;

            if (fields.version ||
                !parse_signed(value, 0, INT_MAX, &version))
            {
                return SAVE_RESULT_MALFORMED_SAVE;
            }
            fields.version = true;
            if (version != SAVE_FORMAT_VERSION)
            {
                return SAVE_RESULT_UNSUPPORTED_VERSION;
            }
        }
        else if (strcmp(key, "PLAYER_NAME") == 0)
        {
            size_t length;

            if (fields.player_name ||
                strchr(value, '=') != NULL)
            {
                return SAVE_RESULT_MALFORMED_SAVE;
            }
            length = strlen(value);
            if (length == 0 || length >= PLAYER_NAME_CAPACITY)
            {
                return SAVE_RESULT_VALIDATION_FAILED;
            }
            (void)snprintf(save->persistent.player.name,
                           sizeof(save->persistent.player.name),
                           "%s", value);
            fields.player_name = true;
        }
        else if (strcmp(key, "INVENTORY_SLOT_COUNT") != 0 &&
                 strncmp(key, "INVENTORY_SLOT_", strlen("INVENTORY_SLOT_")) ==
                     0)
        {
            if (!parse_inventory_key(key, value, save, &fields))
            {
                return SAVE_RESULT_MALFORMED_SAVE;
            }
        }
        else
        {
            long number;
            uint64_t unsigned_number;

            recognized = true;
            if (strcmp(key, "PLAYER_CURRENT_HP") == 0)
            {
                if (fields.player_current_hp ||
                    !parse_signed(value, 0, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.current_hp = (int)number;
                fields.player_current_hp = true;
            }
            else if (strcmp(key, "PLAYER_CURRENT_ENERGY") == 0)
            {
                if (fields.player_current_energy ||
                    !parse_signed(value, 0, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.current_energy = (int)number;
                fields.player_current_energy = true;
            }
            else if (strcmp(key, "PLAYER_LEVEL") == 0)
            {
                if (fields.player_level ||
                    !parse_signed(value, 1, PLAYER_LEVEL_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.level = (unsigned int)number;
                fields.player_level = true;
            }
            else if (strcmp(key, "PLAYER_EXPERIENCE") == 0)
            {
                if (fields.player_experience ||
                    !parse_unsigned64(value, UINT32_MAX,
                                      &unsigned_number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.experience =
                    (uint32_t)unsigned_number;
                fields.player_experience = true;
            }
            else if (strcmp(key, "BASE_MAX_HP") == 0)
            {
                if (fields.base_max_hp ||
                    !parse_signed(value, 1, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.base_attributes.max_hp =
                    (int)number;
                fields.base_max_hp = true;
            }
            else if (strcmp(key, "BASE_MAX_ENERGY") == 0)
            {
                if (fields.base_max_energy ||
                    !parse_signed(value, 1, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.base_attributes.max_energy =
                    (int)number;
                fields.base_max_energy = true;
            }
            else if (strcmp(key, "BASE_ATTACK") == 0)
            {
                if (fields.base_attack ||
                    !parse_signed(value, 0, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.base_attributes.attack =
                    (int)number;
                fields.base_attack = true;
            }
            else if (strcmp(key, "BASE_DEFENSE") == 0)
            {
                if (fields.base_defense ||
                    !parse_signed(value, 0, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.player.base_attributes.defense =
                    (int)number;
                fields.base_defense = true;
            }
            else if (strcmp(key, "WORLD_MAP_ID") == 0)
            {
                if (fields.map_id ||
                    !parse_signed(value, MAP_RESIDENTIAL_DISTRICT,
                                  MAP_COUNT - 1, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.world.current_map = (MapId)number;
                fields.map_id = true;
            }
            else if (strcmp(key, "WORLD_POSITION_X") == 0)
            {
                if (fields.position_x ||
                    !parse_signed(value, 0, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.world.position.x = (int)number;
                fields.position_x = true;
            }
            else if (strcmp(key, "WORLD_POSITION_Y") == 0)
            {
                if (fields.position_y ||
                    !parse_signed(value, 0, INT_MAX, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.world.position.y = (int)number;
                fields.position_y = true;
            }
            else if (strcmp(key, "INVENTORY_SLOT_COUNT") == 0)
            {
                if (fields.inventory_slot_count ||
                    !parse_signed(value, 0, INVENTORY_SLOT_CAPACITY,
                                  &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.inventory.slot_count = (size_t)number;
                fields.inventory_slot_count = true;
            }
            else if (strcmp(key, "EQUIPMENT_BODY") == 0 ||
                     strcmp(key, "EQUIPMENT_ACCESSORY") == 0 ||
                     strcmp(key, "EQUIPMENT_HANDS") == 0)
            {
                if (!parse_signed(value, ITEM_NONE, ITEM_COUNT - 1,
                                  &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                if (number != ITEM_NONE &&
                    item_get_definition((ItemId)number) == NULL)
                {
                    return SAVE_RESULT_VALIDATION_FAILED;
                }
                if (strcmp(key, "EQUIPMENT_BODY") == 0)
                {
                    if (fields.equipment_body)
                    {
                        return SAVE_RESULT_MALFORMED_SAVE;
                    }
                    save->persistent.equipment.item_ids[EQUIPMENT_SLOT_BODY] = (ItemId)number;
                    fields.equipment_body = true;
                }
                else if (strcmp(key, "EQUIPMENT_ACCESSORY") == 0)
                {
                    if (fields.equipment_accessory)
                    {
                        return SAVE_RESULT_MALFORMED_SAVE;
                    }
                    save->persistent.equipment.item_ids[EQUIPMENT_SLOT_ACCESSORY] = (ItemId)number;
                    fields.equipment_accessory = true;
                }
                else
                {
                    if (fields.equipment_hands)
                    {
                        return SAVE_RESULT_MALFORMED_SAVE;
                    }
                    save->persistent.equipment.item_ids[EQUIPMENT_SLOT_HANDS] = (ItemId)number;
                    fields.equipment_hands = true;
                }
            }
            else if (strcmp(key, "NARRATIVE_INSTABILITY") == 0)
            {
                if (fields.instability ||
                    !parse_signed(value, 0, 100, &number))
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
                save->persistent.narrative.instability = (uint8_t)number;
                fields.instability = true;
            }
            else if (strcmp(key, "STORY_FLAGS") == 0)
            {
                if (fields.story_flags ||
                    !parse_unsigned64(value, UINT64_MAX,
                                      &unsigned_number) ||
                    (unsigned_number & ~STORY_FLAGS_KNOWN_MASK) != 0)
                {
                    return SAVE_RESULT_VALIDATION_FAILED;
                }
                save->persistent.narrative.story_flags = unsigned_number;
                fields.story_flags = true;
            }
            else if (strcmp(key, "KNOWN_FACTS") == 0)
            {
                if (fields.known_facts ||
                    !parse_unsigned64(value, UINT64_MAX,
                                      &unsigned_number) ||
                    (unsigned_number & ~STORY_FACTS_KNOWN_MASK) != 0)
                {
                    return SAVE_RESULT_VALIDATION_FAILED;
                }
                save->persistent.narrative.known_facts = unsigned_number;
                fields.known_facts = true;
            }
            else
            {
                char prefix[64];
                bool found = false;

                for (int id = WORLD_EVENT_RESIDENTIAL_TRACE;
                     id < WORLD_EVENT_COUNT; ++id)
                {
                    (void)snprintf(prefix, sizeof(prefix),
                                   "WORLD_EVENT_%d", id);
                    if (strcmp(key, prefix) == 0)
                    {
                        if (fields.triggered_events[id] ||
                            !parse_bool(value,
                                        &save->persistent.world
                                             .triggered_events[id]))
                        {
                            return SAVE_RESULT_MALFORMED_SAVE;
                        }
                        fields.triggered_events[id] = true;
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    for (int id = WORLD_OBJECT_RESIDENTIAL_TERMINAL;
                         id < WORLD_OBJECT_COUNT; ++id)
                    {
                        (void)snprintf(prefix, sizeof(prefix),
                                       "WORLD_OBJECT_%d_DISCOVERED", id);
                        if (strcmp(key, prefix) == 0)
                        {
                            if (fields.discovered_objects[id] ||
                                !parse_bool(
                                    value,
                                    &save->persistent.world
                                         .discovered_objects[id]))
                            {
                                return SAVE_RESULT_MALFORMED_SAVE;
                            }
                            fields.discovered_objects[id] = true;
                            found = true;
                            break;
                        }
                        (void)snprintf(prefix, sizeof(prefix),
                                       "WORLD_OBJECT_%d_INTERACTED", id);
                        if (strcmp(key, prefix) == 0)
                        {
                            if (fields.interacted_objects[id] ||
                                !parse_bool(
                                    value,
                                    &save->persistent.world
                                         .interacted_objects[id]))
                            {
                                return SAVE_RESULT_MALFORMED_SAVE;
                            }
                            fields.interacted_objects[id] = true;
                            found = true;
                            break;
                        }
                    }
                }
                if (!found)
                {
                    for (int id = QUEST_LOST_MEMORY; id < QUEST_COUNT;
                         ++id)
                    {
                        (void)snprintf(prefix, sizeof(prefix),
                                       "QUEST_%d_STATUS", id);
                        if (strcmp(key, prefix) == 0)
                        {
                            if (fields.quest_status[id] ||
                                !parse_signed(value, QUEST_STATUS_INACTIVE,
                                              QUEST_STATUS_COUNT - 1,
                                              &number))
                            {
                                return SAVE_RESULT_MALFORMED_SAVE;
                            }
                            save->persistent.narrative.quests[id].status =
                                (QuestStatus)number;
                            fields.quest_status[id] = true;
                            found = true;
                            break;
                        }
                        (void)snprintf(prefix, sizeof(prefix),
                                       "QUEST_%d_STAGE", id);
                        if (strcmp(key, prefix) == 0)
                        {
                            if (fields.quest_stage[id] ||
                                !parse_signed(value, 0, 3, &number))
                            {
                                return SAVE_RESULT_MALFORMED_SAVE;
                            }
                            save->persistent.narrative.quests[id]
                                .completed_stage = (uint8_t)number;
                            fields.quest_stage[id] = true;
                            found = true;
                            break;
                        }
                        (void)snprintf(prefix, sizeof(prefix),
                                       "QUEST_%d_REWARD", id);
                        if (strcmp(key, prefix) == 0)
                        {
                            bool reward;

                            if (fields.quest_reward[id] ||
                                !parse_bool(value, &reward))
                            {
                                return SAVE_RESULT_MALFORMED_SAVE;
                            }
                            save->persistent.narrative.quests[id]
                                .reward_issued = reward;
                            fields.quest_reward[id] = true;
                            found = true;
                            break;
                        }
                    }
                }
                if (!found)
                {
                    return SAVE_RESULT_MALFORMED_SAVE;
                }
            }
        }
        (void)recognized;
        (void)line_number;
    }

    if (ferror(file))
    {
        return SAVE_RESULT_FILE_READ_ERROR;
    }

    if (!fields.signature || !fields.version ||
        !fields.player_name || !fields.player_current_hp ||
        !fields.player_current_energy || !fields.player_level ||
        !fields.player_experience || !fields.base_max_hp ||
        !fields.base_max_energy || !fields.base_attack ||
        !fields.base_defense || !fields.map_id ||
        !fields.position_x || !fields.position_y ||
        !fields.inventory_slot_count ||
        !fields.equipment_body ||
        !fields.equipment_accessory ||
        !fields.equipment_hands ||
        !fields.instability || !fields.story_flags ||
        !fields.known_facts)
    {
        return SAVE_RESULT_MALFORMED_SAVE;
    }
    for (int id = WORLD_EVENT_RESIDENTIAL_TRACE;
         id < WORLD_EVENT_COUNT; ++id)
    {
        if (!fields.triggered_events[id])
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
    }
    for (int id = WORLD_OBJECT_RESIDENTIAL_TERMINAL;
         id < WORLD_OBJECT_COUNT; ++id)
    {
        if (!fields.discovered_objects[id] ||
            !fields.interacted_objects[id])
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
    }
    for (size_t i = 0; i < INVENTORY_SLOT_CAPACITY; ++i)
    {
        if (!fields.inventory_slot_items[i] ||
            !fields.inventory_slot_quantities[i])
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
    }
    for (int id = QUEST_LOST_MEMORY; id < QUEST_COUNT; ++id)
    {
        if (!fields.quest_status[id] ||
            !fields.quest_stage[id] ||
            !fields.quest_reward[id])
        {
            return SAVE_RESULT_MALFORMED_SAVE;
        }
    }

    if (!persistent_is_valid(&save->persistent))
    {
        return SAVE_RESULT_VALIDATION_FAILED;
    }
    return SAVE_RESULT_OK;
}

bool save_capture(const GameState *game, SaveData *save)
{
    if (game == NULL || save == NULL)
    {
        return false;
    }
    if (active_combat(game) || !persistent_is_valid(&game->persistent))
    {
        return false;
    }

    save->persistent = game->persistent;
    return true;
}

bool save_build_aux_path(const char *path, const char *suffix,
                         char *auxiliary, size_t auxiliary_size)
{
    size_t length;
    size_t suffix_length;

    if (path == NULL || path[0] == '\0' ||
        auxiliary == NULL || auxiliary_size == 0 ||
        suffix == NULL)
    {
        return false;
    }
    length = strlen(path);
    suffix_length = strlen(suffix);
    if (length >= 4 &&
        strcmp(path + length - 4, ".sav") == 0)
    {
        size_t required = length - 4 + suffix_length + 1;

        if (required <= auxiliary_size)
        {
            (void)memcpy(auxiliary, path, length - 4);
            (void)memcpy(auxiliary + length - 4, suffix,
                         suffix_length + 1);
            return true;
        }
    }
    else if (length + suffix_length + 1 <= auxiliary_size)
    {
        (void)memcpy(auxiliary, path, length);
        (void)memcpy(auxiliary + length, suffix, suffix_length + 1);
        return true;
    }
    return false;
}

static bool derive_auxiliary_path(const char *path, const char *suffix,
                                  char *auxiliary, size_t auxiliary_size)
{
    return save_build_aux_path(path, suffix, auxiliary, auxiliary_size);
}

static bool write_save_file(FILE *file, const SaveData *save)
{
    const PersistentState *persistent = &save->persistent;
    const InventoryState *inventory = &persistent->inventory;
    const EquipmentState *equipment = &persistent->equipment;
    const NarrativeState *narrative = &persistent->narrative;

    if (fprintf(file, "SIGNATURE=%s\n", SAVE_FORMAT_SIGNATURE) < 0 ||
        fprintf(file, "VERSION=%d\n", SAVE_FORMAT_VERSION) < 0 ||
        fprintf(file, "PLAYER_NAME=%s\n", persistent->player.name) < 0 ||
        fprintf(file, "PLAYER_CURRENT_HP=%d\n",
                persistent->player.current_hp) < 0 ||
        fprintf(file, "PLAYER_CURRENT_ENERGY=%d\n",
                persistent->player.current_energy) < 0 ||
        fprintf(file, "PLAYER_LEVEL=%u\n",
                persistent->player.level) < 0 ||
        fprintf(file, "PLAYER_EXPERIENCE=%" PRIu32 "\n",
                persistent->player.experience) < 0 ||
        fprintf(file, "BASE_MAX_HP=%d\n",
                persistent->player.base_attributes.max_hp) < 0 ||
        fprintf(file, "BASE_MAX_ENERGY=%d\n",
                persistent->player.base_attributes.max_energy) < 0 ||
        fprintf(file, "BASE_ATTACK=%d\n",
                persistent->player.base_attributes.attack) < 0 ||
        fprintf(file, "BASE_DEFENSE=%d\n",
                persistent->player.base_attributes.defense) < 0 ||
        fprintf(file, "WORLD_MAP_ID=%d\n",
                (int)persistent->world.current_map) < 0 ||
        fprintf(file, "WORLD_POSITION_X=%d\n",
                persistent->world.position.x) < 0 ||
        fprintf(file, "WORLD_POSITION_Y=%d\n",
                persistent->world.position.y) < 0)
    {
        return false;
    }

    for (int id = WORLD_EVENT_RESIDENTIAL_TRACE;
         id < WORLD_EVENT_COUNT; ++id)
    {
        if (fprintf(file, "WORLD_EVENT_%d=%d\n", id,
                    persistent->world.triggered_events[id] ? 1 : 0) < 0)
        {
            return false;
        }
    }
    for (int id = WORLD_OBJECT_RESIDENTIAL_TERMINAL;
         id < WORLD_OBJECT_COUNT; ++id)
    {
        if (fprintf(file, "WORLD_OBJECT_%d_DISCOVERED=%d\n", id,
                    persistent->world.discovered_objects[id] ? 1 : 0) < 0 ||
            fprintf(file, "WORLD_OBJECT_%d_INTERACTED=%d\n", id,
                    persistent->world.interacted_objects[id] ? 1 : 0) < 0)
        {
            return false;
        }
    }

    if (fprintf(file, "INVENTORY_SLOT_COUNT=%zu\n",
                inventory->slot_count) < 0)
    {
        return false;
    }
    for (size_t i = 0; i < INVENTORY_SLOT_CAPACITY; ++i)
    {
        ItemId item = ITEM_NONE;
        size_t quantity = 0;

        if (i < inventory->slot_count)
        {
            item = inventory->slots[i].item_id;
            quantity = inventory->slots[i].quantity;
        }
        if (fprintf(file, "INVENTORY_SLOT_%zu_ITEM=%d\n",
                    i, (int)item) < 0 ||
            fprintf(file, "INVENTORY_SLOT_%zu_QUANTITY=%zu\n",
                    i, quantity) < 0)
        {
            return false;
        }
    }
    if (fprintf(file, "EQUIPMENT_BODY=%d\n",
                (int)equipment->item_ids[EQUIPMENT_SLOT_BODY]) < 0 ||
        fprintf(file, "EQUIPMENT_ACCESSORY=%d\n",
                (int)equipment->item_ids[EQUIPMENT_SLOT_ACCESSORY]) < 0 ||
        fprintf(file, "EQUIPMENT_HANDS=%d\n",
                (int)equipment->item_ids[EQUIPMENT_SLOT_HANDS]) < 0 ||
        fprintf(file, "NARRATIVE_INSTABILITY=%u\n",
                (unsigned int)narrative->instability) < 0 ||
        fprintf(file, "STORY_FLAGS=%" PRIu64 "\n",
                narrative->story_flags) < 0 ||
        fprintf(file, "KNOWN_FACTS=%" PRIu64 "\n",
                narrative->known_facts) < 0)
    {
        return false;
    }
    for (int id = QUEST_LOST_MEMORY; id < QUEST_COUNT; ++id)
    {
        const QuestState *quest = &narrative->quests[id];

        if (fprintf(file, "QUEST_%d_STATUS=%d\n",
                    id, (int)quest->status) < 0 ||
            fprintf(file, "QUEST_%d_STAGE=%u\n",
                    id, (unsigned int)quest->completed_stage) < 0 ||
            fprintf(file, "QUEST_%d_REWARD=%d\n",
                    id, quest->reward_issued ? 1 : 0) < 0)
        {
            return false;
        }
    }
    return fflush(file) == 0;
}

static bool regular_file_or_missing(const char *path, bool *exists)
{
    struct stat attributes;

#ifdef _WIN32
    if (stat(path, &attributes) == 0)
    {
#else
    if (lstat(path, &attributes) == 0)
    {
#endif
        *exists = true;
#ifdef _WIN32
        return (attributes.st_mode & _S_IFMT) == _S_IFREG;
#else
        return S_ISREG(attributes.st_mode);
#endif
    }
    *exists = false;
    return errno == ENOENT;
}

static SaveResult read_save_candidate(const char *path, SaveData *save)
{
    FILE *file;
    SaveResult result;
    bool exists;

    if (path == NULL)
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }
    if (!regular_file_or_missing(path, &exists))
    {
        return SAVE_RESULT_FILE_READ_ERROR;
    }
    if (!exists)
    {
        return SAVE_RESULT_FILE_NOT_FOUND;
    }
    file = fopen(path, "rb");
    if (file == NULL)
    {
        return errno == ENOENT
                   ? SAVE_RESULT_FILE_NOT_FOUND
                   : SAVE_RESULT_FILE_READ_ERROR;
    }

    result = parse_save_file(file, save);
    fclose(file);
    return result;
}

bool save_slot_path(unsigned int slot, char *path, size_t path_size)
{
    int written;

    if (slot == 0 || slot > SAVE_SLOT_COUNT || path == NULL ||
        path_size == 0)
    {
        return false;
    }
    written = snprintf(path, path_size, "%s/save_%02u.sav",
                       SAVE_SLOT_DIRECTORY, slot);
    return written >= 0 && (size_t)written < path_size;
}

SaveResult save_get_slot_info(unsigned int slot, SaveSlotInfo *info)
{
    char path[128];
    char backup_path[128];
    SaveData save;
    SaveResult primary_result;
    SaveResult backup_result;

    if (info == NULL || !save_slot_path(slot, path, sizeof(path)) ||
        !derive_auxiliary_path(path, ".bak", backup_path,
                               sizeof(backup_path)))
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }

    *info = (SaveSlotInfo){.status = SAVE_SLOT_EMPTY};
    primary_result = read_save_candidate(path, &save);
    if (primary_result == SAVE_RESULT_OK)
    {
        info->status = SAVE_SLOT_OCCUPIED;
    }
    else
    {
        backup_result = read_save_candidate(backup_path, &save);
        if (backup_result == SAVE_RESULT_OK)
        {
            info->status = SAVE_SLOT_RECOVERABLE;
        }
        else if (primary_result == SAVE_RESULT_FILE_NOT_FOUND &&
                 backup_result == SAVE_RESULT_FILE_NOT_FOUND)
        {
            return SAVE_RESULT_OK;
        }
        else
        {
            info->status = SAVE_SLOT_CORRUPTED;
            return SAVE_RESULT_OK;
        }
    }

    (void)snprintf(info->player_name, sizeof(info->player_name), "%s",
                   save.persistent.player.name);
    info->level = save.persistent.player.level;
    info->location = save.persistent.world.current_map;
    return SAVE_RESULT_OK;
}

SaveResult save_delete_slot(unsigned int slot)
{
    char path[128];
    char backup_path[128];
    char temporary_path[128];
    bool has_primary;
    bool has_backup;
    bool has_temporary;
    SaveData candidate;

    if (!save_slot_path(slot, path, sizeof(path)) ||
        !derive_auxiliary_path(path, ".bak", backup_path,
                               sizeof(backup_path)) ||
        !derive_auxiliary_path(path, ".tmp", temporary_path,
                               sizeof(temporary_path)))
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }
    if (!regular_file_or_missing(path, &has_primary) ||
        !regular_file_or_missing(backup_path, &has_backup) ||
        !regular_file_or_missing(temporary_path, &has_temporary))
    {
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    if (!has_primary && !has_backup)
    {
        return SAVE_RESULT_FILE_NOT_FOUND;
    }

    if (has_temporary && remove(temporary_path) != 0)
    {
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }

    // Keep the copy that loading would use until the final removal.
    if (has_primary && has_backup &&
        read_save_candidate(path, &candidate) != SAVE_RESULT_OK &&
        read_save_candidate(backup_path, &candidate) == SAVE_RESULT_OK)
    {
        if (remove(path) != 0 || remove(backup_path) != 0)
        {
            return SAVE_RESULT_FILE_WRITE_ERROR;
        }
    }
    else if ((has_backup && remove(backup_path) != 0) ||
             (has_primary && remove(path) != 0))
    {
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    return SAVE_RESULT_OK;
}

SaveResult save_validate_file(const char *path)
{
    SaveData save;

    if (path == NULL)
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }
    return read_save_candidate(path, &save);
}

SaveResult save_write(const GameState *game, const char *path)
{
    SaveData save;
    FILE *file;
    char temporary_path[1024];
    char backup_path[1024];
    bool primary_existed;
    bool backup_exists;
    bool temporary_exists;
    bool primary_moved = false;
    SaveData previous;

    if (game == NULL || path == NULL)
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }
    if (active_combat(game))
    {
        return SAVE_RESULT_ACTIVE_COMBAT;
    }
    if (!save_capture(game, &save))
    {
        return SAVE_RESULT_INVALID_STATE;
    }
    if (!derive_auxiliary_path(path, ".tmp",
                               temporary_path, sizeof(temporary_path)) ||
        !derive_auxiliary_path(path, ".bak",
                               backup_path, sizeof(backup_path)))
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }

    if (!regular_file_or_missing(path, &primary_existed) ||
        !regular_file_or_missing(backup_path, &backup_exists) ||
        !regular_file_or_missing(temporary_path, &temporary_exists))
    {
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }

    file = fopen(temporary_path, "wb");
    if (file == NULL)
    {
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    if (!write_save_file(file, &save))
    {
        fclose(file);
        remove(temporary_path);
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    if (fclose(file) != 0)
    {
        remove(temporary_path);
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    if (save_validate_file(temporary_path) != SAVE_RESULT_OK)
    {
        remove(temporary_path);
        return SAVE_RESULT_VALIDATION_FAILED;
    }

    if (primary_existed &&
        read_save_candidate(path, &previous) == SAVE_RESULT_OK)
    {
        if ((backup_exists && remove(backup_path) != 0) ||
            rename(path, backup_path) != 0)
        {
            remove(temporary_path);
            return SAVE_RESULT_FILE_WRITE_ERROR;
        }
        primary_moved = true;
    }
    else if (primary_existed && remove(path) != 0)
    {
        remove(temporary_path);
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    if (rename(temporary_path, path) != 0)
    {
        if (primary_moved)
        {
            (void)rename(backup_path, path);
        }
        return SAVE_RESULT_FILE_WRITE_ERROR;
    }
    return SAVE_RESULT_OK;
}

SaveResult save_load(GameState *game, const char *path)
{
    SaveData save;
    SaveResult primary_result;
    char backup_path[1024];
    SaveResult backup_result;
    GameState candidate;

    if (game == NULL || path == NULL)
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }
    if (active_combat(game))
    {
        return SAVE_RESULT_ACTIVE_COMBAT;
    }
    if (!derive_auxiliary_path(path, ".bak",
                               backup_path, sizeof(backup_path)))
    {
        return SAVE_RESULT_INVALID_ARGUMENT;
    }

    primary_result = read_save_candidate(path, &save);
    if (primary_result != SAVE_RESULT_OK)
    {
        backup_result = read_save_candidate(backup_path, &save);
        if (backup_result != SAVE_RESULT_OK)
        {
            if (primary_result == SAVE_RESULT_FILE_NOT_FOUND &&
                backup_result == SAVE_RESULT_FILE_NOT_FOUND)
            {
                return SAVE_RESULT_FILE_NOT_FOUND;
            }
            return SAVE_RESULT_BACKUP_RECOVERY_FAILED;
        }
    }

    candidate = *game;
    candidate.persistent = save.persistent;
    if (!persistent_is_valid(&candidate.persistent) ||
        !inventory_validate(&candidate.persistent.inventory) ||
        !equipment_validate(&candidate.persistent.equipment) ||
        !world_state_validate(&candidate.persistent.world) ||
        !combat_validate(&candidate.combat) ||
        !story_validate(&candidate.persistent.narrative))
    {
        return SAVE_RESULT_VALIDATION_FAILED;
    }

    *game = candidate;
    return SAVE_RESULT_OK;
}
