// All functions and structures explained in corrisponding header file !!!

#include <inttypes.h>
#include <stdio.h>

#include "ui.h"

static char tile_symbol(const GameState *game, const MapDefinition *map,
                        Position position)
{
    const MapObjectDefinition *object;
    const MapTransitionDefinition *transition;
    const MapEventDefinition *event;
    TileType tile;

    if (position.x == game->persistent.world.position.x &&
        position.y == game->persistent.world.position.y)
    {
        return '@';
    }

    object = world_get_object_at(map, position);
    if (object != NULL)
    {
        return 'T';
    }

    transition = world_get_transition_at(map, position);
    if (transition != NULL)
    {
        return '>';
    }

    event = world_get_event_at(map, position);
    if (event != NULL && event->id > WORLD_EVENT_NONE &&
        event->id < WORLD_EVENT_COUNT &&
        (event->policy == WORLD_EVENT_REPEATABLE ||
         !game->persistent.world.triggered_events[event->id]))
    {
        return '!';
    }

    if (!world_get_tile(map, position, &tile))
    {
        return '?';
    }

    switch (tile)
    {
    case TILE_FLOOR:
        return '.';
    case TILE_WALL:
        return '#';
    case TILE_RUBBLE:
        return ':';
    default:
        return '?';
    }
}

static void show_player_resources(const GameState *game)
{
    EffectiveAttributes effective;

    if (inventory_calculate_effective_attributes(
            &game->persistent.player, &game->persistent.equipment,
            &effective) !=
        INVENTORY_RESULT_OK)
    {
        puts("Player attributes are unavailable.");
        return;
    }

    printf("HP: %d/%d  Energy: %d/%d\n",
           game->persistent.player.current_hp, effective.max_hp,
           game->persistent.player.current_energy, effective.max_energy);
}

void ui_show_main_menu(void)
{
    puts("");
    puts("=== LAIN - FRAGMENTED REALITY ===");
    puts("1. Start new game");
    puts("L. Load saved game");
    puts("Q. Exit");
}

void ui_show_game_screen(const GameState *game)
{
    const MapDefinition *map;
    const char *zone_name;

    puts("");
    puts("=== EXPLORATION ===");
    if (game == NULL)
    {
        puts("Game state is unavailable.");
        return;
    }

    printf("Player: %.*s\n", PLAYER_NAME_CAPACITY,
           game->persistent.player.name);
    show_player_resources(game);
    map = world_get_map(game->persistent.world.current_map);
    if (map == NULL)
    {
        puts("The current area is unavailable.");
        return;
    }

    zone_name = world_zone_name(map->zone);
    printf("Area: %s\n", zone_name == NULL ? "Unknown" : zone_name);
    for (size_t y = 0; y < map->height; ++y)
    {
        putchar('|');
        for (size_t x = 0; x < map->width; ++x)
        {
            putchar(tile_symbol(game, map,
                                (Position){(int)x, (int)y}));
        }
        puts("|");
    }
    puts("@ You  # Wall  : Rubble  T Terminal  ! Event  > Transition");
    puts("W/A/S/D: move");
    puts("E: interact");
    puts("I: inventory  O: equipment  J: quest log");
    puts("Y: Save slots");
    puts("M: return to the main menu");
    puts("Q: exit");
}

void ui_show_world_result(const WorldActionResult *result)
{
    if (result == NULL)
    {
        return;
    }
    if (result->event_count > WORLD_ACTION_MAX_TOUCHED_TILES ||
        result->discovered_object_count >
            WORLD_ACTION_MAX_TOUCHED_TILES)
    {
        puts("Invalid world action result.");
        return;
    }

    switch (result->status)
    {
    case WORLD_ACTION_MOVED:
        break;
    case WORLD_ACTION_TRANSITIONED:
    {
        const char *zone_name = world_zone_name(result->destination_zone);
        printf("You entered %s.\n",
               zone_name == NULL ? "an unknown area" : zone_name);
        break;
    }
    case WORLD_ACTION_INTERACTED:
    {
        const MapObjectDefinition *object =
            world_get_object_by_id(result->object_id);
        if (object != NULL)
        {
            printf("%s\n", object->message);
        }
        break;
    }
    case WORLD_ACTION_BLOCKED:
        if (result->failure == WORLD_FAILURE_BOUNDARY)
        {
            puts("You cannot move beyond the map boundary.");
        }
        else if (result->failure == WORLD_FAILURE_IMPASSABLE_TERRAIN)
        {
            puts("The way is blocked.");
        }
        else if (result->failure == WORLD_FAILURE_INVALID_TRANSITION)
        {
            puts("The transition cannot be used.");
        }
        break;
    case WORLD_ACTION_NO_OBJECT:
        puts("There is nothing here to interact with.");
        break;
    case WORLD_ACTION_ALREADY_USED:
        puts("This object has already been used.");
        break;
    case WORLD_ACTION_INVALID_STATE:
        puts("The world action could not be completed.");
        break;
    }

    for (size_t i = 0; i < result->event_count; ++i)
    {
        const MapEventDefinition *event =
            world_get_event_by_id(result->event_ids[i]);
        if (event != NULL)
        {
            puts(event->message);
        }
    }

    for (size_t i = 0; i < result->discovered_object_count; ++i)
    {
        const MapObjectDefinition *object =
            world_get_object_by_id(result->discovered_object_ids[i]);
        if (object != NULL)
        {
            printf("Object discovered: %s.\n", object->name);
        }
    }
}

void ui_show_inventory_screen(const GameState *game, size_t selection)
{
    if (game == NULL ||
        !inventory_validate(&game->persistent.inventory))
    {
        puts("Inventory state is unavailable.");
        return;
    }

    puts("");
    puts("=== INVENTORY ===");
    show_player_resources(game);
    printf("Slots: %zu/%d\n", game->persistent.inventory.slot_count,
           INVENTORY_SLOT_CAPACITY);
    if (game->persistent.inventory.slot_count == 0)
    {
        puts("Inventory is empty.");
    }
    else
    {
        for (size_t i = 0; i < game->persistent.inventory.slot_count; ++i)
        {
            const InventorySlot *slot =
                &game->persistent.inventory.slots[i];
            const ItemDefinition *item =
                item_get_definition(slot->item_id);

            printf("%c %zu. %s x%zu\n",
                   i == selection ? '>' : ' ',
                   i + 1,
                   item == NULL ? "Unknown item" : item->name,
                   slot->quantity);
        }
    }
    puts("N/P: select  V: inspect  U: use  F: equip");
    puts("O: equipment  M: return to exploration  Q: exit");
}

void ui_show_equipment_screen(const GameState *game, EquipmentSlot selection)
{
    EffectiveAttributes effective;

    if (game == NULL ||
        !equipment_validate(&game->persistent.equipment))
    {
        puts("Equipment state is unavailable.");
        return;
    }
    if (selection < EQUIPMENT_SLOT_BODY ||
        selection >= EQUIPMENT_SLOT_COUNT)
    {
        puts("Equipment selection is invalid.");
        return;
    }

    puts("");
    puts("=== EQUIPMENT ===");
    show_player_resources(game);
    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i)
    {
        ItemId id = game->persistent.equipment.item_ids[i];
        const ItemDefinition *item = item_get_definition(id);
        const char *slot_name = equipment_slot_name((EquipmentSlot)i);

        printf("%c %s: %s\n",
               (EquipmentSlot)i == selection ? '>' : ' ',
               slot_name == NULL ? "Unknown slot" : slot_name,
               item == NULL ? "Empty" : item->name);
    }

    if (inventory_calculate_effective_attributes(
            &game->persistent.player, &game->persistent.equipment,
            &effective) ==
        INVENTORY_RESULT_OK)
    {
        printf("Effective: HP %d  Energy %d  Attack %d  Defense %d\n",
               effective.max_hp, effective.max_energy,
               effective.attack, effective.defense);
    }
    puts("N/P: select slot  V: inspect  X: unequip");
    puts("I: inventory  M: return to exploration  Q: exit");
}

void ui_show_combat_screen(const GameState *game)
{
    const EnemyDefinition *enemy;

    if (game == NULL || !combat_validate(&game->combat))
    {
        puts("Combat state is unavailable.");
        return;
    }

    enemy = combat_get_enemy_definition(game->combat.enemy.enemy_id);
    if (game->combat.outcome == COMBAT_OUTCOME_NOT_STARTED ||
        enemy == NULL)
    {
        puts("No combat encounter is active.");
        return;
    }

    puts("");
    puts("=== COMBAT ===");
    printf("Player: %.*s  Level: %u  XP: %" PRIu32 "\n",
           PLAYER_NAME_CAPACITY, game->persistent.player.name,
           game->persistent.player.level,
           game->persistent.player.experience);
    show_player_resources(game);
    printf("%s: %d/%d HP\n", enemy->name, game->combat.enemy.current_hp,
           enemy->max_hp);

    if (game->combat.outcome == COMBAT_OUTCOME_ACTIVE)
    {
        puts("B: attack  C: abilities  I: items  R: escape");
        puts("Q: exit");
    }
    else if (game->combat.outcome == COMBAT_OUTCOME_VICTORY)
    {
        puts("Victory.");
        if (game->combat.reward_claimed)
        {
            puts("Victory reward claimed. M: return to exploration");
        }
        else
        {
            puts("G: claim victory reward before returning to exploration.");
        }
    }
    else if (game->combat.outcome == COMBAT_OUTCOME_DEFEAT)
    {
        puts("Defeat. Returning to exploration.");
    }
    else if (game->combat.outcome == COMBAT_OUTCOME_ESCAPED)
    {
        puts("You escaped. Returning to exploration.");
    }
}

void ui_show_combat_abilities(const GameState *game, size_t selection)
{
    if (game == NULL || !combat_validate(&game->combat) ||
        game->combat.outcome != COMBAT_OUTCOME_ACTIVE)
    {
        puts("Combat state is unavailable.");
        return;
    }
    if (selection >= ABILITY_COUNT - 1)
    {
        puts("Ability selection is invalid.");
        return;
    }

    puts("");
    puts("=== ABILITIES ===");
    for (size_t i = 1; i < ABILITY_COUNT; ++i)
    {
        const AbilityDefinition *ability =
            combat_get_ability_definition((AbilityId)i);

        if (ability != NULL)
        {
            printf("%c %s - %d energy: %s\n",
                   i - 1 == selection ? '>' : ' ',
                   ability->name, ability->energy_cost,
                   ability->description);
        }
    }
    puts("N/P: select  T: use ability  M: return to combat");
}

void ui_show_combat_items(const GameState *game, size_t selection)
{
    if (game == NULL || !combat_validate(&game->combat) ||
        game->combat.outcome != COMBAT_OUTCOME_ACTIVE ||
        !inventory_validate(&game->persistent.inventory))
    {
        puts("Combat inventory is unavailable.");
        return;
    }

    puts("");
    puts("=== COMBAT ITEMS ===");
    if (game->persistent.inventory.slot_count == 0)
    {
        puts("Inventory is empty.");
    }
    for (size_t i = 0; i < game->persistent.inventory.slot_count; ++i)
    {
        const InventorySlot *slot =
            &game->persistent.inventory.slots[i];
        const ItemDefinition *item = item_get_definition(slot->item_id);

        printf("%c %zu. %s x%zu\n",
               i == selection ? '>' : ' ',
               i + 1,
               item == NULL ? "Unknown item" : item->name,
               slot->quantity);
    }
    puts("N/P: select  U: use consumable  M: return to combat");
}

static const char *quest_status_name(QuestStatus status)
{
    switch (status)
    {
    case QUEST_STATUS_INACTIVE:
        return "Inactive";
    case QUEST_STATUS_ACTIVE:
        return "Active";
    case QUEST_STATUS_COMPLETED:
        return "Completed";
    case QUEST_STATUS_FAILED:
        return "Failed";
    case QUEST_STATUS_COUNT:
        break;
    }
    return "Invalid";
}

static const char *story_result_message(StoryResult result)
{
    switch (result)
    {
    case STORY_RESULT_OK:
        return "Dialogue choice completed.";
    case STORY_RESULT_INVALID_ARGUMENT:
        return "Dialogue action received invalid arguments.";
    case STORY_RESULT_INVALID_STATE:
        return "Dialogue is unavailable because the story state is invalid.";
    case STORY_RESULT_INVALID_DIALOGUE:
        return "This dialogue is unavailable.";
    case STORY_RESULT_INVALID_CHOICE:
        return "The selected dialogue choice is invalid.";
    case STORY_RESULT_CHOICE_UNAVAILABLE:
        return "That dialogue choice is no longer available.";
    case STORY_RESULT_TRANSACTION_FAILED:
        return "The dialogue choice could not be completed; no changes were made.";
    case STORY_RESULT_PROGRESS_UNAVAILABLE:
        return "The required story progress has not been completed.";
    case STORY_RESULT_ALREADY_COMPLETED:
        return "This story event has already been completed.";
    }
    return "The dialogue action could not be completed.";
}

StoryResult ui_show_dialogue_screen(const PersistentState *persistent,
                                    const EchoState *echo,
                                    DialogueId dialogue, size_t selection,
                                    DialogueView *view)
{
    StoryResult result;

    if (view == NULL)
    {
        puts("Dialogue view is unavailable.");
        return STORY_RESULT_INVALID_ARGUMENT;
    }

    result = story_get_dialogue_view_with_echo(
        persistent, echo, dialogue, view);
    if (result != STORY_RESULT_OK)
    {
        puts(story_result_message(result));
        return result;
    }

    puts("");
    puts("=== DIALOGUE ===");
    printf("%s\n", view->speaker);
    puts(view->text);
    if (view->choice_count == 0)
    {
        puts("No choices are currently available.");
    }
    else
    {
        for (size_t i = 0; i < view->choice_count; ++i)
        {
            printf("%c %zu. %s\n",
                   i == selection ? '>' : ' ',
                   i + 1, view->choices[i].text);
        }
    }
    puts("N/P: select  T: confirm  M: return to exploration");
    return STORY_RESULT_OK;
}

void ui_show_quest_log(const PersistentState *persistent, size_t selection)
{
    if (persistent == NULL || selection >= QUEST_COUNT - 1)
    {
        puts("Quest log is unavailable.");
        return;
    }

    puts("");
    puts("=== QUEST LOG ===");
    for (size_t i = 0; i < QUEST_COUNT - 1; ++i)
    {
        QuestView view;
        QuestId quest = (QuestId)(i + 1);

        if (!story_get_quest_view(persistent, quest, &view))
        {
            puts("Quest data is unavailable.");
            return;
        }

        printf("%c %s [%s]\n",
               i == selection ? '>' : ' ',
               view.title, quest_status_name(view.status));
        printf("  Progress: %u/%u\n",
               (unsigned int)view.stage,
               (unsigned int)view.objective_count);
        printf("  Objective: %s\n", view.current_objective);
        if (view.status == QUEST_STATUS_COMPLETED)
        {
            puts("  Reward: issued.");
        }
        else if (view.ready_to_complete)
        {
            puts("  Reward: ready to claim.");
        }
        else
        {
            puts("  Reward: not claimable.");
        }
    }
    puts("N/P: select quest  M: return to exploration");
}

void ui_show_dialogue_action_result(StoryResult result,
                                    DialogueChoiceId choice)
{
    if (result != STORY_RESULT_OK)
    {
        puts(story_result_message(result));
        return;
    }

    switch (choice)
    {
    case DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH:
        puts("You agree to search the archive.");
        break;
    case DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE:
        puts("The archive trace is erased.");
        break;
    case DIALOGUE_CHOICE_RESTORE_RELAY:
        puts("The relay is restored and its reward is claimed.");
        break;
    case DIALOGUE_CHOICE_DECRYPT_MESSAGE:
        puts("You decrypt the unknown message.");
        break;
    case DIALOGUE_CHOICE_PRESERVE_MESSAGE:
        puts("You leave the message unread.");
        break;
    case DIALOGUE_CHOICE_NONE:
    case DIALOGUE_CHOICE_COUNT:
        puts("Dialogue choice completed.");
        break;
    }
}

void ui_show_quest_reward_result(QuestId quest, bool claimed)
{
    const char *title;

    switch (quest)
    {
    case QUEST_LOST_MEMORY:
        title = "Lost Memory";
        break;
    case QUEST_BROKEN_SIGNAL:
        title = "Broken Signal";
        break;
    case QUEST_UNKNOWN_MESSAGE:
        title = "The Unknown Message";
        break;
    case QUEST_NONE:
    case QUEST_COUNT:
    default:
        title = "Quest";
        break;
    }

    if (claimed)
    {
        printf("%s reward claimed.\n", title);
    }
    else
    {
        printf("Could not claim the %s reward; no state was changed.\n",
               title);
    }
}

void ui_show_ending(const StoryEndingView *view)
{
    if (view == NULL)
    {
        puts("The ending could not be displayed.");
        return;
    }

    puts("");
    printf("=== %s ===\n", view->title);
    puts(view->revelation);
    puts(view->archive_reflection);
    puts(view->relay_reflection);
    puts(view->message_reflection);
    puts(view->phantom_reflection);
    puts(view->erasure);
}

void ui_show_combat_action_result(CombatResult result)
{
    const char *message = combat_result_message(result);

    puts(message == NULL ? "Combat action failed." : message);
}

void ui_show_combat_reward(uint32_t experience, unsigned int levels_gained)
{
    printf("Victory reward: %" PRIu32 " XP.\n", experience);
    if (levels_gained == 0)
    {
        puts("No level gained.");
    }
    else
    {
        printf("Level increased by %u.\n", levels_gained);
    }
}

void ui_show_item_details(ItemId id)
{
    const ItemDefinition *item = item_get_definition(id);
    const char *category_name;

    if (item == NULL)
    {
        puts("Item not found.");
        return;
    }

    category_name = item_category_name(item->category);
    puts("");
    printf("=== %s ===\n", item->name);
    printf("Category: %s\n",
           category_name == NULL ? "Unknown" : category_name);
    puts(item->description);
    printf("Stackable: %s (maximum stack %zu)\n",
           item->stackable ? "yes" : "no", item->max_stack);
    if (item->category == ITEM_CATEGORY_CONSUMABLE)
    {
        printf("Restores: %d HP, %d energy\n",
               item->hp_restore, item->energy_restore);
    }
    else if (item->category == ITEM_CATEGORY_EQUIPMENT)
    {
        printf("Slot: %s\n", equipment_slot_name(item->equipment_slot));
        printf("Bonuses: +%d max HP, +%d max energy, +%d attack, "
               "+%d defense\n",
               item->bonuses.max_hp, item->bonuses.max_energy,
               item->bonuses.attack, item->bonuses.defense);
    }
}

void ui_show_inventory_result(InventoryResult result)
{
    switch (result)
    {
    case INVENTORY_RESULT_OK:
        puts("Inventory action completed.");
        break;
    case INVENTORY_RESULT_INVALID_ARGUMENT:
        puts("Invalid inventory action.");
        break;
    case INVENTORY_RESULT_INVALID_STATE:
        puts("Inventory or equipment state is invalid.");
        break;
    case INVENTORY_RESULT_INVALID_ITEM:
        puts("Invalid item.");
        break;
    case INVENTORY_RESULT_INVALID_QUANTITY:
        puts("Invalid quantity.");
        break;
    case INVENTORY_RESULT_FULL:
        puts("Inventory is full.");
        break;
    case INVENTORY_RESULT_INSUFFICIENT_QUANTITY:
    case INVENTORY_RESULT_ITEM_NOT_FOUND:
        puts("The selected item is not available.");
        break;
    case INVENTORY_RESULT_NOT_CONSUMABLE:
        puts("That item cannot be used.");
        break;
    case INVENTORY_RESULT_NOT_EQUIPMENT:
        puts("That item cannot be equipped.");
        break;
    case INVENTORY_RESULT_ALREADY_EQUIPPED:
        puts("That item is already equipped.");
        break;
    case INVENTORY_RESULT_NO_EQUIPMENT:
        puts("There is no equipment in that slot.");
        break;
    case INVENTORY_RESULT_EFFECT_NOT_APPLICABLE:
        puts("That item's effect cannot be applied now.");
        break;
    case INVENTORY_RESULT_INVALID_PLAYER:
        puts("Player attributes are invalid.");
        break;
    case INVENTORY_RESULT_ATTRIBUTE_OVERFLOW:
        puts("Equipment attributes exceed supported limits.");
        break;
    }
}

void ui_show_invalid_action(GameMode mode)
{
    puts("");
    puts("Invalid input.");

    if (mode == GAME_MODE_MAIN_MENU)
    {
        puts("Choose 1 to start, L to load, or Q to exit.");
    }
    else if (mode == GAME_MODE_EXPLORATION)
    {
        puts("Use W/A/S/D to move, E to interact, I for inventory, "
             "O for equipment, J for quests, Y for Save / Load, "
             "M for the menu, or Q to exit.");
    }
    else if (mode == GAME_MODE_INVENTORY)
    {
        puts("Use N/P to select, V to inspect, U to use, F to equip, "
             "O for equipment, M to return, or Q to exit.");
    }
    else if (mode == GAME_MODE_EQUIPMENT)
    {
        puts("Use N/P to select a slot, V to inspect, X to unequip, "
             "I for inventory, M to return, or Q to exit.");
    }
    else if (mode == GAME_MODE_COMBAT)
    {
        puts("Use B to attack, C for abilities, I for items, or R to escape.");
    }
    else if (mode == GAME_MODE_COMBAT_ABILITIES)
    {
        puts("Use N/P to select, T to use the ability, or M to return.");
    }
    else if (mode == GAME_MODE_COMBAT_ITEMS)
    {
        puts("Use N/P to select, U to use an item, or M to return.");
    }
    else if (mode == GAME_MODE_DIALOGUE)
    {
        puts("Use N/P to select a choice, T to confirm, or M to return.");
    }
    else if (mode == GAME_MODE_QUEST_LOG)
    {
        puts("Use N/P to select a quest or M to return.");
    }
    else if (mode == GAME_MODE_SAVE_LOAD)
    {
        puts("Use H to save, L to load, M to return, or Q to exit.");
    }
}

static const char *save_slot_status_name(SaveSlotStatus status)
{
    switch (status)
    {
    case SAVE_SLOT_EMPTY:
        return "Empty";
    case SAVE_SLOT_OCCUPIED:
        return "Occupied";
    case SAVE_SLOT_RECOVERABLE:
        return "Recoverable from backup";
    case SAVE_SLOT_CORRUPTED:
        return "Corrupted";
    }
    return "Unavailable";
}

void ui_show_save_load_screen(const SaveSlotInfo slots[SAVE_SLOT_COUNT],
                              size_t selection, SaveSlotPrompt prompt, bool load_only)
{
    puts("");
    puts("=== SAVE SLOTS ===");
    if (slots == NULL || selection >= SAVE_SLOT_COUNT)
    {
        puts("Save slot information is unavailable.");
        return;
    }
    for (size_t i = 0; i < SAVE_SLOT_COUNT; ++i)
    {
        const SaveSlotInfo *slot = &slots[i];

        printf("%c Slot %zu: %s",
               i == selection ? '>' : ' ', i + 1,
               save_slot_status_name(slot->status));
        if (slot->status == SAVE_SLOT_OCCUPIED ||
            slot->status == SAVE_SLOT_RECOVERABLE)
        {
            const MapDefinition *map = world_get_map(slot->location);
            const char *location =
                map == NULL ? "Unknown" : world_zone_name(map->zone);

            printf(" | %.*s | Level %u | %s",
                   PLAYER_NAME_CAPACITY, slot->player_name, slot->level,
                   location == NULL ? "Unknown" : location);
        }
        putchar('\n');
    }
    if (prompt == SAVE_SLOT_PROMPT_OVERWRITE)
    {
        puts("Overwrite this slot? T: confirm  M: cancel");
    }
    else if (prompt == SAVE_SLOT_PROMPT_DELETE)
    {
        puts("Delete this slot? T: confirm  M: cancel");
    }
    else
    {
        SaveSlotStatus status = slots[selection].status;

        printf("N/P: select");
        if (!load_only)
        {
            printf("  H: %s", status == SAVE_SLOT_EMPTY ? "save" : "overwrite");
        }
        if (status == SAVE_SLOT_OCCUPIED || status == SAVE_SLOT_RECOVERABLE)
        {
            printf("  L: load");
        }
        if (!load_only && status != SAVE_SLOT_EMPTY)
        {
            printf("  X: delete");
        }
        puts(load_only ? "\nM: return to main menu  Q: exit"
                       : "\nM: return to exploration  Q: exit");
    }
}

void ui_show_load_success(void)
{
    puts("Game loaded.");
}

void ui_show_save_result(SaveResult result)
{
    switch (result)
    {
    case SAVE_RESULT_OK:
        puts("Save operation completed successfully.");
        break;
    case SAVE_RESULT_INVALID_ARGUMENT:
        puts("Invalid save operation.");
        break;
    case SAVE_RESULT_ACTIVE_COMBAT:
        puts("Saving and loading are unavailable during active combat.");
        break;
    case SAVE_RESULT_INVALID_STATE:
        puts("The current game state cannot be saved.");
        break;
    case SAVE_RESULT_FILE_NOT_FOUND:
        puts("The save file was not found.");
        break;
    case SAVE_RESULT_FILE_READ_ERROR:
        puts("The save file could not be read.");
        break;
    case SAVE_RESULT_FILE_WRITE_ERROR:
        puts("The save file could not be written, replaced, or deleted.");
        break;
    case SAVE_RESULT_UNSUPPORTED_VERSION:
        puts("The save format version is not supported.");
        break;
    case SAVE_RESULT_MALFORMED_SAVE:
        puts("The save file is malformed.");
        break;
    case SAVE_RESULT_VALIDATION_FAILED:
        puts("The save file contains invalid game state.");
        break;
    case SAVE_RESULT_BACKUP_RECOVERY_FAILED:
        puts("The primary save and backup are missing or invalid.");
        break;
    }
}

void ui_show_echo_result(EchoResult result)
{
    switch (result)
    {
    case ECHO_RESULT_OK:
        puts("Echo memories recognized.");
        break;
    case ECHO_RESULT_MISSING:
        break;
    case ECHO_RESULT_INVALID_ARGUMENT:
    case ECHO_RESULT_FILE_READ_ERROR:
    case ECHO_RESULT_FILE_WRITE_ERROR:
    case ECHO_RESULT_UNSUPPORTED_VERSION:
    case ECHO_RESULT_MALFORMED:
    case ECHO_RESULT_VALIDATION_FAILED:
    case ECHO_RESULT_BACKUP_RECOVERY_FAILED:
        puts("Echo memory unavailable; the normal save was still loaded.");
        break;
    }
}

void ui_show_exit_message(void)
{
    puts("");
    puts("Goodbye.");
}
