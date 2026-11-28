#ifndef LAIN_UI_H
#define LAIN_UI_H

#include "game_types.h"
#include "combat.h"
#include "inventory.h"
#include "story.h"
#include "world.h"
#include "save.h"

void ui_show_main_menu(void);
void ui_show_game_screen(const GameState *game);
void ui_show_world_result(const WorldActionResult *result);
void ui_show_inventory_screen(const GameState *game, size_t selection);
void ui_show_equipment_screen(const GameState *game, EquipmentSlot selection);
void ui_show_combat_screen(const GameState *game);
void ui_show_combat_abilities(const GameState *game, size_t selection);
void ui_show_combat_items(const GameState *game, size_t selection);
StoryResult ui_show_dialogue_screen(const PersistentState *persistent,
                                    DialogueId dialogue, size_t selection,
                                    DialogueView *view);
void ui_show_quest_log(const PersistentState *persistent, size_t selection);
void ui_show_dialogue_action_result(StoryResult result,
                                    DialogueChoiceId choice);
void ui_show_quest_reward_result(QuestId quest, bool claimed);
void ui_show_ending(const StoryEndingView *view);
void ui_show_combat_action_result(CombatResult result);
void ui_show_combat_reward(uint32_t experience, unsigned int levels_gained);
void ui_show_item_details(ItemId id);
void ui_show_inventory_result(InventoryResult result);
void ui_show_invalid_action(GameMode mode);
void ui_show_exit_message(void);
void ui_show_save_load_screen(void);
void ui_show_save_result(SaveResult result);

#endif
