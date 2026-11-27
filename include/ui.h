#ifndef LAIN_UI_H
#define LAIN_UI_H

#include "game_types.h"
#include "combat.h"
#include "inventory.h"
#include "world.h"

void ui_show_main_menu(void);
void ui_show_game_screen(const GameState *game);
void ui_show_world_result(const WorldActionResult *result);
void ui_show_inventory_screen(const GameState *game, size_t selection);
void ui_show_equipment_screen(const GameState *game, EquipmentSlot selection);
void ui_show_combat_screen(const GameState *game);
void ui_show_combat_abilities(const GameState *game, size_t selection);
void ui_show_combat_items(const GameState *game, size_t selection);
void ui_show_combat_action_result(CombatResult result);
void ui_show_combat_reward(uint32_t experience, unsigned int levels_gained);
void ui_show_item_details(ItemId id);
void ui_show_inventory_result(InventoryResult result);
void ui_show_invalid_action(GameMode mode);
void ui_show_exit_message(void);

#endif
