#ifndef LAIN_GAME_H
#define LAIN_GAME_H

#include <stdbool.h>

#include "combat.h"
#include "game_types.h"
#include "story.h"
#include "save.h"

bool game_init(GameState *game);
bool game_run(GameState *game);
CombatResult game_start_combat(GameState *game, EnemyId enemy_id);
StoryResult game_apply_dialogue_choice(GameState *game, DialogueId dialogue,
                                       DialogueChoiceId choice);

#endif
