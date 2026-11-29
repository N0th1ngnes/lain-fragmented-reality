#ifndef LAIN_STORY_H
#define LAIN_STORY_H

#include "game_types.h"

// is different quests

#define STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED (UINT64_C(1) << 0)
#define STORY_FLAG_ARCHIVE_ERASED (UINT64_C(1) << 1)
#define STORY_FLAG_SIGNAL_REPAIRED (UINT64_C(1) << 2)
#define STORY_FLAG_MESSAGE_DECODED (UINT64_C(1) << 3)
#define STORY_FLAG_MESSAGE_PRESERVED (UINT64_C(1) << 4)
#define STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED (UINT64_C(1) << 5)
#define STORY_FLAG_WIRED_PHANTOM_DEFEATED (UINT64_C(1) << 6)
#define STORY_FLAG_FINAL_ENCOUNTER_STARTED (UINT64_C(1) << 7)
#define STORY_FLAG_ENDING_TRIGGERED (UINT64_C(1) << 8)

#define STORY_FLAGS_KNOWN_MASK                                        \
    (STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED | STORY_FLAG_ARCHIVE_ERASED | \
     STORY_FLAG_SIGNAL_REPAIRED | STORY_FLAG_MESSAGE_DECODED |        \
     STORY_FLAG_MESSAGE_PRESERVED |                                   \
     STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED |                     \
     STORY_FLAG_WIRED_PHANTOM_DEFEATED |                              \
     STORY_FLAG_FINAL_ENCOUNTER_STARTED | STORY_FLAG_ENDING_TRIGGERED)

#define STORY_FACT_RESIDENTIAL_TRACE (UINT64_C(1) << 0)
#define STORY_FACT_ABANDONED_ARRIVAL (UINT64_C(1) << 1)
#define STORY_FACT_STATIC_FRAGMENT_DEFEATED (UINT64_C(1) << 2)
#define STORY_FACT_LABYRINTH_FRAGMENT (UINT64_C(1) << 3)
#define STORY_FACT_MEMORY_PARASITE_DEFEATED (UINT64_C(1) << 4)
#define STORY_FACT_WIRED_PULSE (UINT64_C(1) << 5)
#define STORY_FACT_DISTORTED_MEMORY (UINT64_C(1) << 6)
#define STORY_FACT_DISTORTED_HUMAN_DEFEATED (UINT64_C(1) << 7)
#define STORY_FACT_CYBERNETIC_LAIN_DEFEATED (UINT64_C(1) << 8)

// what we made from whole story

typedef enum
{
    STORY_FACT_ID_RESIDENTIAL_TRACE = 0,
    STORY_FACT_ID_ABANDONED_ARRIVAL = 1,
    STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED = 2,
    STORY_FACT_ID_LABYRINTH_FRAGMENT = 3,
    STORY_FACT_ID_MEMORY_PARASITE_DEFEATED = 4,
    STORY_FACT_ID_WIRED_PULSE = 5,
    STORY_FACT_ID_DISTORTED_MEMORY = 6,
    STORY_FACT_ID_DISTORTED_HUMAN_DEFEATED = 7,
    STORY_FACT_ID_CYBERNETIC_LAIN_DEFEATED = 8,
    STORY_FACT_ID_COUNT = 9,
    STORY_FACT_ID_INVALID = -1
} StoryFactId;

#define STORY_FACTS_KNOWN_MASK                                             \
    (STORY_FACT_RESIDENTIAL_TRACE | STORY_FACT_ABANDONED_ARRIVAL |         \
     STORY_FACT_STATIC_FRAGMENT_DEFEATED | STORY_FACT_LABYRINTH_FRAGMENT | \
     STORY_FACT_MEMORY_PARASITE_DEFEATED | STORY_FACT_WIRED_PULSE |        \
     STORY_FACT_DISTORTED_MEMORY | STORY_FACT_DISTORTED_HUMAN_DEFEATED |   \
     STORY_FACT_CYBERNETIC_LAIN_DEFEATED)

#define QUEST_LOST_MEMORY_OBJECTIVE_COUNT 2U
#define QUEST_BROKEN_SIGNAL_OBJECTIVE_COUNT 2U
#define QUEST_UNKNOWN_MESSAGE_OBJECTIVE_COUNT 3U
#define STORY_INSTABILITY_WIRED_PULSE 75U

// and that is to list story completion

typedef struct
{
    QuestId id;
    const char *title;
    const char *description;
    QuestStatus status;
    uint8_t stage;
    uint8_t objective_count;
    const char *current_objective;
    bool ready_to_complete;
} QuestView;

// npcs are terminals mostly

typedef enum
{
    NPC_NONE = 0,
    NPC_ARCHIVE_ATTENDANT = 1,
    NPC_RELAY_OPERATOR = 2,
    NPC_UNKNOWN_MESSAGE_SOURCE = 3,
    NPC_COUNT = 4
} NpcId;

// dialogs for previous typedef

typedef enum
{
    DIALOGUE_NONE = 0,
    DIALOGUE_ARCHIVE_TERMINAL = 1,
    DIALOGUE_RELAY_TERMINAL = 2,
    DIALOGUE_UNKNOWN_MESSAGE = 3,
    DIALOGUE_COUNT = 4
} DialogueId;

// some terminals will have choices

typedef enum
{
    DIALOGUE_CHOICE_NONE = 0,
    DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH = 1,
    DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE = 2,
    DIALOGUE_CHOICE_RESTORE_RELAY = 3,
    DIALOGUE_CHOICE_DECRYPT_MESSAGE = 4,
    DIALOGUE_CHOICE_PRESERVE_MESSAGE = 5,
    DIALOGUE_CHOICE_COUNT = 6
} DialogueChoiceId;

// reactions on quests

typedef enum
{
    STORY_RESULT_OK = 0,
    STORY_RESULT_INVALID_ARGUMENT,
    STORY_RESULT_INVALID_STATE,
    STORY_RESULT_INVALID_DIALOGUE,
    STORY_RESULT_INVALID_CHOICE,
    STORY_RESULT_CHOICE_UNAVAILABLE,
    STORY_RESULT_TRANSACTION_FAILED,
    STORY_RESULT_PROGRESS_UNAVAILABLE,
    STORY_RESULT_ALREADY_COMPLETED
} StoryResult;

// for dialogue window

typedef struct
{
    DialogueChoiceId id;
    const char *text;
} DialogueChoiceView;

// dialogue window

typedef struct
{
    DialogueId id;
    NpcId npc_id;
    const char *speaker;
    const char *text;
    const DialogueChoiceView *choices;
    size_t choice_count;
} DialogueView;

// ending

typedef struct
{
    const char *title;
    const char *revelation;
    const char *archive_reflection;
    const char *relay_reflection;
    const char *message_reflection;
    const char *phantom_reflection;
    const char *erasure;
} StoryEndingView;

// is echo mechanic

typedef enum
{
    GLITCH_BAND_INVALID = -1,
    GLITCH_BAND_STABLE = 0,
    GLITCH_BAND_UNSTABLE,
    GLITCH_BAND_DISTORTED,
    GLITCH_BAND_CRITICAL,
    GLITCH_BAND_COUNT
} GlitchBand;

// whole story managing

bool story_initialize(NarrativeState *narrative);
bool story_validate(const NarrativeState *narrative);
GlitchBand story_glitch_band(const NarrativeState *narrative);
StoryResult story_adjust_instability(PersistentState *state, int delta);
bool story_record_fact(PersistentState *persistent, StoryFactId fact);
bool story_start_quest(PersistentState *persistent, QuestId quest);
bool story_claim_quest_reward(PersistentState *persistent, QuestId quest);
bool story_get_quest_view(const PersistentState *persistent, QuestId quest,
                          QuestView *view);
StoryResult story_get_dialogue_view(const PersistentState *state,
                                    DialogueId dialogue, DialogueView *view);
StoryResult story_get_dialogue_view_with_echo(
    const PersistentState *state, const EchoState *echo,
    DialogueId dialogue, DialogueView *view);
StoryResult story_apply_dialogue_choice(PersistentState *state,
                                        DialogueId dialogue,
                                        DialogueChoiceId choice);
bool story_final_encounter_available(const PersistentState *state);
StoryResult story_mark_wired_phantom_defeated(PersistentState *state);
StoryResult story_mark_wired_phantom_encounter_started(
    PersistentState *state);
StoryResult story_mark_final_encounter_started(PersistentState *state);
StoryResult story_complete_ending(PersistentState *state);
StoryResult story_get_ending_view(const PersistentState *state,
                                  StoryEndingView *view);

#endif
