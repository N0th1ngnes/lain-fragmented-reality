// All functions and structures explained in corrisponding header file !!!

#include "story.h"

#include "combat.h"
#include "echo_save.h"
#include "inventory.h"
#include "world.h"

enum
{
    DIALOGUE_INSTABILITY_ACCEPT_ARCHIVE = 5,
    DIALOGUE_INSTABILITY_DELETE_ARCHIVE = 20,
    DIALOGUE_INSTABILITY_RESTORE_RELAY = -15,
    DIALOGUE_INSTABILITY_DECRYPT_MESSAGE = 15,
    DIALOGUE_INSTABILITY_PRESERVE_MESSAGE = -10
};

typedef struct
{
    const char *title;
    const char *description;
    const char *objectives[QUEST_UNKNOWN_MESSAGE_OBJECTIVE_COUNT];
    const char *turn_in_objective;
    uint8_t objective_count;
    ItemId reward_item;
} QuestDefinition;

typedef struct
{
    NpcId npc_id;
    const char *speaker;
    const char *text;
    const DialogueChoiceView *choices;
    size_t choice_count;
} DialogueDefinition;

static const DialogueChoiceView archive_choices[] = {
    {DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH, "Search the archive trace."},
    {DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE, "Delete the archive trace."}};

static const DialogueChoiceView relay_choices[] = {
    {DIALOGUE_CHOICE_RESTORE_RELAY, "Restore the relay."}};

static const DialogueChoiceView message_choices[] = {
    {DIALOGUE_CHOICE_DECRYPT_MESSAGE, "Decrypt the unknown message."},
    {DIALOGUE_CHOICE_PRESERVE_MESSAGE, "Preserve the message unread."}};

static const DialogueDefinition dialogue_definitions[DIALOGUE_COUNT] = {
    [DIALOGUE_ARCHIVE_TERMINAL] = {
        NPC_ARCHIVE_ATTENDANT,
        "Archive Attendant",
        "A damaged archive trace may reveal what was lost.",
        archive_choices,
        sizeof(archive_choices) / sizeof(archive_choices[0])},
    [DIALOGUE_RELAY_TERMINAL] = {NPC_RELAY_OPERATOR, "Relay Operator", "The relay can be restored once its signal and source are understood.", relay_choices, sizeof(relay_choices) / sizeof(relay_choices[0])},
    [DIALOGUE_UNKNOWN_MESSAGE] = {NPC_UNKNOWN_MESSAGE_SOURCE, "Unknown Sender", "An unread message waits at the edge of the signal.", message_choices, sizeof(message_choices) / sizeof(message_choices[0])}};

static const QuestDefinition quest_definitions[QUEST_COUNT] = {
    [QUEST_LOST_MEMORY] = {
        "Lost Memory",
        "Recover the missing memory linked to the abandoned city.",
        {"Reach the Abandoned City.", "Defeat the Static Fragment.", NULL},
        "Claim the reward at the archive terminal.",
        QUEST_LOST_MEMORY_OBJECTIVE_COUNT,
        ITEM_IDENTITY_FRAGMENT},
    [QUEST_BROKEN_SIGNAL] = {"Broken Signal", "Trace the damaged signal and restore the relay.", {"Find the Labyrinth Fragment.", "Defeat the Memory Parasite.", NULL}, "Claim the reward by repairing the relay.", QUEST_BROKEN_SIGNAL_OBJECTIVE_COUNT, ITEM_SIGNAL_SHIELD},
    [QUEST_UNKNOWN_MESSAGE] = {"The Unknown Message", "Follow the message through the Wired and distorted reality.", {"Encounter the Wired Pulse.", "Discover the Distorted Memory.", "Defeat the Distorted Human."}, "Claim the reward through the message interaction.", QUEST_UNKNOWN_MESSAGE_OBJECTIVE_COUNT, ITEM_ENCRYPTED_MESSAGE}};

static const StoryFactId quest_objective_facts[QUEST_COUNT]
                                              [QUEST_UNKNOWN_MESSAGE_OBJECTIVE_COUNT] = {
                                                  [QUEST_LOST_MEMORY] = {
                                                      STORY_FACT_ID_ABANDONED_ARRIVAL,
                                                      STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED},
                                                  [QUEST_BROKEN_SIGNAL] = {STORY_FACT_ID_LABYRINTH_FRAGMENT, STORY_FACT_ID_MEMORY_PARASITE_DEFEATED},
                                                  [QUEST_UNKNOWN_MESSAGE] = {STORY_FACT_ID_WIRED_PULSE, STORY_FACT_ID_DISTORTED_MEMORY, STORY_FACT_ID_DISTORTED_HUMAN_DEFEATED}};

static const DialogueDefinition *dialogue_definition(DialogueId id)
{
    int dialogue_index = (int)id;

    if (dialogue_index <= DIALOGUE_NONE ||
        dialogue_index >= DIALOGUE_COUNT)
    {
        return NULL;
    }
    return &dialogue_definitions[dialogue_index];
}

static const QuestDefinition *quest_definition(QuestId id)
{
    int quest_index = (int)id;

    if (quest_index <= QUEST_NONE || quest_index >= QUEST_COUNT)
    {
        return NULL;
    }
    return &quest_definitions[quest_index];
}

static bool dialogue_state_is_valid(const PersistentState *state)
{
    return state != NULL && world_state_validate(&state->world) &&
           story_validate(&state->narrative) &&
           inventory_validate(&state->inventory) &&
           equipment_validate(&state->equipment) &&
           combat_validate_player_state(&state->player, &state->equipment);
}

static bool dialogue_choice_belongs(DialogueId dialogue,
                                    DialogueChoiceId choice)
{
    const DialogueDefinition *definition = dialogue_definition(dialogue);

    if (definition == NULL)
    {
        return false;
    }
    for (size_t i = 0; i < definition->choice_count; ++i)
    {
        if (definition->choices[i].id == choice)
        {
            return true;
        }
    }
    return false;
}

static uint64_t story_fact_mask(StoryFactId fact)
{
    switch (fact)
    {
    case STORY_FACT_ID_RESIDENTIAL_TRACE:
        return STORY_FACT_RESIDENTIAL_TRACE;
    case STORY_FACT_ID_ABANDONED_ARRIVAL:
        return STORY_FACT_ABANDONED_ARRIVAL;
    case STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED:
        return STORY_FACT_STATIC_FRAGMENT_DEFEATED;
    case STORY_FACT_ID_LABYRINTH_FRAGMENT:
        return STORY_FACT_LABYRINTH_FRAGMENT;
    case STORY_FACT_ID_MEMORY_PARASITE_DEFEATED:
        return STORY_FACT_MEMORY_PARASITE_DEFEATED;
    case STORY_FACT_ID_WIRED_PULSE:
        return STORY_FACT_WIRED_PULSE;
    case STORY_FACT_ID_DISTORTED_MEMORY:
        return STORY_FACT_DISTORTED_MEMORY;
    case STORY_FACT_ID_DISTORTED_HUMAN_DEFEATED:
        return STORY_FACT_DISTORTED_HUMAN_DEFEATED;
    case STORY_FACT_ID_CYBERNETIC_LAIN_DEFEATED:
        return STORY_FACT_CYBERNETIC_LAIN_DEFEATED;
    case STORY_FACT_ID_COUNT:
    case STORY_FACT_ID_INVALID:
        return 0;
    }
    return 0;
}

static bool broken_signal_can_be_completed(
    const PersistentState *persistent)
{
    PersistentState candidate = *persistent;
    QuestState *quest = &candidate.narrative.quests[QUEST_BROKEN_SIGNAL];
    QuestView view;

    if (quest->status == QUEST_STATUS_INACTIVE)
    {
        if (!story_start_quest(&candidate, QUEST_BROKEN_SIGNAL))
        {
            return false;
        }
    }
    else if (quest->status != QUEST_STATUS_ACTIVE)
    {
        return false;
    }

    return story_get_quest_view(&candidate, QUEST_BROKEN_SIGNAL, &view) &&
           view.ready_to_complete;
}

static bool dialogue_choice_preconditions(const PersistentState *state,
                                          DialogueId dialogue,
                                          DialogueChoiceId choice)
{
    switch (dialogue)
    {
    case DIALOGUE_ARCHIVE_TERMINAL:
        return (state->narrative.story_flags &
                (STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED |
                 STORY_FLAG_ARCHIVE_ERASED)) == 0;
    case DIALOGUE_RELAY_TERMINAL:
        return choice == DIALOGUE_CHOICE_RESTORE_RELAY &&
               (state->narrative.story_flags &
                STORY_FLAG_SIGNAL_REPAIRED) == 0 &&
               broken_signal_can_be_completed(state);
    case DIALOGUE_UNKNOWN_MESSAGE:
        return (state->narrative.story_flags &
                (STORY_FLAG_MESSAGE_DECODED |
                 STORY_FLAG_MESSAGE_PRESERVED)) == 0;
    case DIALOGUE_NONE:
    case DIALOGUE_COUNT:
        return false;
    }
    return false;
}

static bool dialogue_choice_visible(const PersistentState *state,
                                    DialogueId dialogue,
                                    DialogueChoiceId choice)
{
    if (!dialogue_choice_preconditions(state, dialogue, choice))
    {
        return false;
    }
    if (choice == DIALOGUE_CHOICE_RESTORE_RELAY)
    {
        PersistentState candidate = *state;

        if (candidate.narrative.quests[QUEST_BROKEN_SIGNAL].status ==
            QUEST_STATUS_INACTIVE)
        {
            if (!story_start_quest(&candidate, QUEST_BROKEN_SIGNAL))
            {
                return false;
            }
        }
        return story_claim_quest_reward(&candidate, QUEST_BROKEN_SIGNAL);
    }
    return true;
}

static uint8_t clamp_instability_delta(uint8_t instability, int delta)
{
    if (delta > 0)
    {
        int room = 100 - (int)instability;

        return delta >= room ? 100 : (uint8_t)((int)instability + delta);
    }
    if (delta < 0)
    {
        return delta <= -(int)instability
                   ? 0
                   : (uint8_t)((int)instability + delta);
    }
    return instability;
}

static uint8_t quest_fact_prefix(const NarrativeState *narrative,
                                 QuestId quest)
{
    const QuestDefinition *definition = quest_definition(quest);
    uint8_t stage = 0;

    if (definition == NULL)
    {
        return 0;
    }
    while (stage < definition->objective_count)
    {
        StoryFactId fact = quest_objective_facts[quest][stage];
        uint64_t mask = story_fact_mask(fact);

        if (mask == 0 || (narrative->known_facts & mask) == 0)
        {
            break;
        }
        ++stage;
    }
    return stage;
}

static void advance_active_quest(NarrativeState *narrative, QuestId quest)
{
    QuestState *state = &narrative->quests[quest];
    uint8_t fact_prefix = quest_fact_prefix(narrative, quest);

    if (state->status == QUEST_STATUS_ACTIVE &&
        state->completed_stage < fact_prefix)
    {
        state->completed_stage = fact_prefix;
    }
}

static bool final_progression_complete(const NarrativeState *narrative)
{
    bool archive_resolved;
    bool message_resolved;

    if (narrative == NULL)
    {
        return false;
    }

    if ((narrative->story_flags & STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) != 0)
    {
        archive_resolved =
            narrative->quests[QUEST_LOST_MEMORY].status ==
            QUEST_STATUS_COMPLETED;
    }
    else if ((narrative->story_flags & STORY_FLAG_ARCHIVE_ERASED) != 0)
    {
        QuestStatus status =
            narrative->quests[QUEST_LOST_MEMORY].status;

        archive_resolved = status == QUEST_STATUS_INACTIVE ||
                           status == QUEST_STATUS_FAILED;
    }
    else
    {
        archive_resolved = false;
    }

    message_resolved =
        (narrative->story_flags &
         (STORY_FLAG_MESSAGE_DECODED | STORY_FLAG_MESSAGE_PRESERVED)) != 0 &&
        narrative->quests[QUEST_UNKNOWN_MESSAGE].status ==
            QUEST_STATUS_COMPLETED;

    return archive_resolved &&
           (narrative->story_flags & STORY_FLAG_SIGNAL_REPAIRED) != 0 &&
           narrative->quests[QUEST_BROKEN_SIGNAL].status ==
               QUEST_STATUS_COMPLETED &&
           message_resolved &&
           (narrative->story_flags &
            (STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED |
             STORY_FLAG_WIRED_PHANTOM_DEFEATED)) ==
               (STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED |
                STORY_FLAG_WIRED_PHANTOM_DEFEATED);
}

bool story_initialize(NarrativeState *narrative)
{
    if (narrative == NULL)
    {
        return false;
    }

    *narrative = (NarrativeState){0};
    return true;
}

bool story_validate(const NarrativeState *narrative)
{
    if (narrative == NULL || narrative->instability > 100 ||
        (narrative->story_flags & ~STORY_FLAGS_KNOWN_MASK) != 0 ||
        (narrative->known_facts & ~STORY_FACTS_KNOWN_MASK) != 0 ||
        (narrative->story_flags &
         (STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED | STORY_FLAG_ARCHIVE_ERASED)) ==
            (STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED | STORY_FLAG_ARCHIVE_ERASED) ||
        (narrative->story_flags &
         (STORY_FLAG_MESSAGE_DECODED | STORY_FLAG_MESSAGE_PRESERVED)) ==
            (STORY_FLAG_MESSAGE_DECODED | STORY_FLAG_MESSAGE_PRESERVED))
    {
        return false;
    }

    if (narrative->quests[QUEST_NONE].status != QUEST_STATUS_INACTIVE ||
        narrative->quests[QUEST_NONE].completed_stage != 0 ||
        narrative->quests[QUEST_NONE].reward_issued)
    {
        return false;
    }

    for (int i = QUEST_LOST_MEMORY; i < QUEST_COUNT; ++i)
    {
        QuestId id = (QuestId)i;
        const QuestState *quest = &narrative->quests[i];
        const QuestDefinition *definition = quest_definition(id);
        uint8_t fact_prefix = quest_fact_prefix(narrative, id);

        if (definition == NULL ||
            (int)quest->status < QUEST_STATUS_INACTIVE ||
            (int)quest->status >= QUEST_STATUS_COUNT ||
            quest->completed_stage > definition->objective_count)
        {
            return false;
        }

        switch (quest->status)
        {
        case QUEST_STATUS_INACTIVE:
            if (quest->completed_stage != 0 || quest->reward_issued)
            {
                return false;
            }
            break;
        case QUEST_STATUS_ACTIVE:
            if (quest->reward_issued ||
                quest->completed_stage != fact_prefix)
            {
                return false;
            }
            break;
        case QUEST_STATUS_COMPLETED:
            if (quest->completed_stage != definition->objective_count ||
                fact_prefix != definition->objective_count ||
                !quest->reward_issued)
            {
                return false;
            }
            break;
        case QUEST_STATUS_FAILED:
            if (quest->reward_issued ||
                quest->completed_stage > fact_prefix)
            {
                return false;
            }
            break;
        case QUEST_STATUS_COUNT:
            return false;
        }
    }

    if (((narrative->story_flags & STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) != 0 &&
         narrative->quests[QUEST_LOST_MEMORY].status ==
             QUEST_STATUS_INACTIVE) ||
        ((narrative->story_flags & STORY_FLAG_ARCHIVE_ERASED) != 0 &&
         narrative->quests[QUEST_LOST_MEMORY].status == QUEST_STATUS_ACTIVE) ||
        ((narrative->story_flags & STORY_FLAG_SIGNAL_REPAIRED) != 0 &&
         narrative->quests[QUEST_BROKEN_SIGNAL].status !=
             QUEST_STATUS_COMPLETED))
    {
        return false;
    }

    if (((narrative->story_flags & STORY_FLAG_WIRED_PHANTOM_DEFEATED) != 0 &&
         (narrative->story_flags &
          STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0) ||
        ((narrative->known_facts &
          STORY_FACT_CYBERNETIC_LAIN_DEFEATED) != 0 &&
         (narrative->story_flags &
          STORY_FLAG_FINAL_ENCOUNTER_STARTED) == 0) ||
        ((narrative->story_flags & STORY_FLAG_FINAL_ENCOUNTER_STARTED) != 0 &&
         !final_progression_complete(narrative)) ||
        ((narrative->story_flags & STORY_FLAG_ENDING_TRIGGERED) != 0 &&
         ((narrative->story_flags & STORY_FLAG_FINAL_ENCOUNTER_STARTED) == 0 ||
          (narrative->known_facts &
           STORY_FACT_CYBERNETIC_LAIN_DEFEATED) == 0)))
    {
        return false;
    }

    return true;
}

GlitchBand story_glitch_band(const NarrativeState *narrative)
{
    if (!story_validate(narrative))
    {
        return GLITCH_BAND_INVALID;
    }
    if (narrative->instability < 25)
    {
        return GLITCH_BAND_STABLE;
    }
    if (narrative->instability < 50)
    {
        return GLITCH_BAND_UNSTABLE;
    }
    if (narrative->instability < 75)
    {
        return GLITCH_BAND_DISTORTED;
    }
    return GLITCH_BAND_CRITICAL;
}

StoryResult story_adjust_instability(PersistentState *state, int delta)
{
    PersistentState candidate;

    if (state == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }

    candidate = *state;
    candidate.narrative.instability = clamp_instability_delta(
        candidate.narrative.instability, delta);
    if (!dialogue_state_is_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }

    *state = candidate;
    return STORY_RESULT_OK;
}

bool story_record_fact(PersistentState *persistent, StoryFactId fact)
{
    uint64_t mask = story_fact_mask(fact);
    PersistentState candidate;
    bool is_new_fact;

    if (persistent == NULL || mask == 0 ||
        !story_validate(&persistent->narrative))
    {
        return false;
    }

    candidate = *persistent;
    is_new_fact = (candidate.narrative.known_facts & mask) == 0;
    candidate.narrative.known_facts |= mask;
    for (int i = QUEST_LOST_MEMORY; i < QUEST_COUNT; ++i)
    {
        advance_active_quest(&candidate.narrative, (QuestId)i);
    }
    if (fact == STORY_FACT_ID_WIRED_PULSE && is_new_fact)
    {
        int increase = (int)STORY_INSTABILITY_WIRED_PULSE -
                       (int)candidate.narrative.instability;

        if (increase > 0 &&
            story_adjust_instability(&candidate, increase) !=
                STORY_RESULT_OK)
        {
            return false;
        }
    }
    if (!story_validate(&candidate.narrative))
    {
        return false;
    }

    *persistent = candidate;
    return true;
}

bool story_start_quest(PersistentState *persistent, QuestId quest)
{
    const QuestDefinition *definition = quest_definition(quest);
    PersistentState candidate;
    QuestState *quest_state;

    if (persistent == NULL || definition == NULL ||
        !story_validate(&persistent->narrative))
    {
        return false;
    }

    candidate = *persistent;
    quest_state = &candidate.narrative.quests[quest];
    if (quest_state->status != QUEST_STATUS_INACTIVE ||
        (quest == QUEST_LOST_MEMORY &&
         (candidate.narrative.story_flags & STORY_FLAG_ARCHIVE_ERASED) != 0))
    {
        return false;
    }

    quest_state->status = QUEST_STATUS_ACTIVE;
    advance_active_quest(&candidate.narrative, quest);
    if (!story_validate(&candidate.narrative))
    {
        return false;
    }

    *persistent = candidate;
    return true;
}

bool story_claim_quest_reward(PersistentState *persistent, QuestId quest)
{
    const QuestDefinition *definition = quest_definition(quest);
    PersistentState candidate;
    QuestState *quest_state;

    if (persistent == NULL || definition == NULL ||
        !story_validate(&persistent->narrative) ||
        !inventory_validate(&persistent->inventory))
    {
        return false;
    }

    candidate = *persistent;
    quest_state = &candidate.narrative.quests[quest];
    if (quest_state->status != QUEST_STATUS_ACTIVE ||
        quest_state->completed_stage != definition->objective_count ||
        quest_state->reward_issued)
    {
        return false;
    }

    if (inventory_add_item(&candidate.inventory, definition->reward_item, 1) !=
        INVENTORY_RESULT_OK)
    {
        return false;
    }

    quest_state->status = QUEST_STATUS_COMPLETED;
    quest_state->reward_issued = true;
    if (!story_validate(&candidate.narrative) ||
        !inventory_validate(&candidate.inventory))
    {
        return false;
    }

    *persistent = candidate;
    return true;
}

bool story_get_quest_view(const PersistentState *persistent, QuestId quest,
                          QuestView *view)
{
    const QuestDefinition *definition = quest_definition(quest);
    const QuestState *quest_state;
    const char *current_objective;
    QuestView candidate;

    if (persistent == NULL || view == NULL || definition == NULL ||
        !story_validate(&persistent->narrative))
    {
        return false;
    }

    quest_state = &persistent->narrative.quests[quest];
    if (quest_state->status == QUEST_STATUS_FAILED)
    {
        current_objective = "Quest failed.";
    }
    else if (quest_state->status == QUEST_STATUS_COMPLETED)
    {
        current_objective = "Quest completed.";
    }
    else if (quest_state->status == QUEST_STATUS_ACTIVE &&
             quest_state->completed_stage == definition->objective_count)
    {
        current_objective = definition->turn_in_objective;
    }
    else
    {
        current_objective = definition->objectives[quest_state->completed_stage];
    }

    candidate = (QuestView){
        quest,
        definition->title,
        definition->description,
        quest_state->status,
        quest_state->completed_stage,
        definition->objective_count,
        current_objective,
        quest_state->status == QUEST_STATUS_ACTIVE &&
            quest_state->completed_stage == definition->objective_count};
    *view = candidate;
    return true;
}

StoryResult story_get_dialogue_view(const PersistentState *state,
                                    DialogueId dialogue, DialogueView *view)
{
    const DialogueDefinition *definition;
    DialogueView candidate;
    const char *text;
    bool choices_available = true;

    if (state == NULL || view == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    definition = dialogue_definition(dialogue);
    if (definition == NULL)
    {
        return STORY_RESULT_INVALID_DIALOGUE;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }

    text = definition->text;
    if (dialogue == DIALOGUE_ARCHIVE_TERMINAL &&
        (state->narrative.story_flags &
         STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) != 0)
    {
        text = "Echo recognition: the archive remembers that you chose to "
               "search it, even when this timeline has loaded an earlier "
               "record.";
    }
    else if (dialogue == DIALOGUE_ARCHIVE_TERMINAL &&
             (state->narrative.story_flags &
              STORY_FLAG_ARCHIVE_ERASED) != 0)
    {
        text = "Echo recognition: another timeline erased this archive "
               "trace, and the terminal still acknowledges that boundary.";
    }
    else if (dialogue == DIALOGUE_ARCHIVE_TERMINAL &&
             (state->narrative.known_facts &
              STORY_FACT_STATIC_FRAGMENT_DEFEATED) != 0)
    {
        text = "The same source marker appears in every hostile signal. "
               "These disturbances are being assembled, not generated at "
               "random.";
    }
    else if (dialogue == DIALOGUE_RELAY_TERMINAL &&
             (state->narrative.story_flags &
              STORY_FLAG_SIGNAL_REPAIRED) != 0)
    {
        text = "Echo recognition: the relay remembers that you restored it "
               "in another timeline, although this save remains unchanged.";
    }
    else if (dialogue == DIALOGUE_RELAY_TERMINAL &&
             (state->narrative.story_flags &
              STORY_FLAG_WIRED_PHANTOM_DEFEATED) != 0)
    {
        text = "The Phantom guarded a reconstruction built from your "
               "fragments. It was keeping the copy from reaching the "
               "surface before it was complete.";
    }
    else if (dialogue == DIALOGUE_UNKNOWN_MESSAGE &&
             (state->narrative.story_flags &
              STORY_FLAG_MESSAGE_DECODED) != 0)
    {
        text = "Echo recognition: the message remembers being decoded in "
               "another timeline. This save can still make its own choice.";
    }
    else if (dialogue == DIALOGUE_UNKNOWN_MESSAGE &&
             (state->narrative.story_flags &
              STORY_FLAG_MESSAGE_PRESERVED) != 0)
    {
        text = "Echo recognition: the preserved message remains present "
               "across timelines, even though this save has not opened it.";
    }
    else if (dialogue == DIALOGUE_UNKNOWN_MESSAGE &&
             (state->narrative.known_facts &
              STORY_FACT_DISTORTED_HUMAN_DEFEATED) != 0)
    {
        text = "The sender's signature matches your earliest memory. "
               "Something in the Wired is rebuilding a second identity "
               "from the data that remains.";
    }

    for (size_t i = 0; i < definition->choice_count; ++i)
    {
        if (!dialogue_choice_visible(state, dialogue,
                                     definition->choices[i].id))
        {
            choices_available = false;
            break;
        }
    }

    candidate = (DialogueView){
        dialogue,
        definition->npc_id,
        definition->speaker,
        text,
        choices_available ? definition->choices : NULL,
        choices_available ? definition->choice_count : 0};
    *view = candidate;
    return STORY_RESULT_OK;
}

StoryResult story_get_dialogue_view_with_echo(
    const PersistentState *state, const EchoState *echo,
    DialogueId dialogue, DialogueView *view)
{
    StoryResult result;

    if (echo == NULL ||
        (echo->memories & ~ECHO_MEMORIES_KNOWN_MASK) != 0)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    result = story_get_dialogue_view(state, dialogue, view);
    if (result != STORY_RESULT_OK)
    {
        return result;
    }

    if (dialogue == DIALOGUE_ARCHIVE_TERMINAL &&
        (echo->memories & ECHO_MEMORY_ARCHIVE_SEARCH) != 0)
    {
        view->text =
            "The archive recognizes your earlier search. The memory "
            "belongs to another timeline; this record remains unchanged.";
    }
    else if (dialogue == DIALOGUE_ARCHIVE_TERMINAL &&
             (echo->memories & ECHO_MEMORY_ARCHIVE_ERASED) != 0)
    {
        view->text =
            "The archive remembers a boundary you chose elsewhere. Its "
            "trace is still available in this timeline.";
    }
    else if (dialogue == DIALOGUE_RELAY_TERMINAL &&
             (echo->memories & ECHO_MEMORY_SIGNAL_REPAIRED) != 0)
    {
        view->text =
            "The relay remembers being restored in another timeline. "
            "This world still needs its own repair.";
    }
    else if (dialogue == DIALOGUE_UNKNOWN_MESSAGE &&
             (echo->memories & ECHO_MEMORY_MESSAGE_DECODED) != 0)
    {
        view->text =
            "The message remembers being decoded elsewhere. This "
            "timeline can still choose whether to open it.";
    }
    else if (dialogue == DIALOGUE_UNKNOWN_MESSAGE &&
             (echo->memories & ECHO_MEMORY_MESSAGE_PRESERVED) != 0)
    {
        view->text =
            "The message remembers being preserved elsewhere. Its "
            "presence does not decide what this timeline will do.";
    }
    return STORY_RESULT_OK;
}

StoryResult story_apply_dialogue_choice(PersistentState *state,
                                        DialogueId dialogue,
                                        DialogueChoiceId choice)
{
    const DialogueDefinition *definition;
    PersistentState candidate;

    if (state == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    definition = dialogue_definition(dialogue);
    if (definition == NULL)
    {
        return STORY_RESULT_INVALID_DIALOGUE;
    }
    if ((int)choice <= DIALOGUE_CHOICE_NONE ||
        (int)choice >= DIALOGUE_CHOICE_COUNT ||
        !dialogue_choice_belongs(dialogue, choice))
    {
        return STORY_RESULT_INVALID_CHOICE;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }
    if (!dialogue_choice_preconditions(state, dialogue, choice))
    {
        return STORY_RESULT_CHOICE_UNAVAILABLE;
    }

    candidate = *state;
    switch (choice)
    {
    case DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH:
        if (candidate.narrative.quests[QUEST_LOST_MEMORY].status ==
                QUEST_STATUS_INACTIVE &&
            !story_start_quest(&candidate, QUEST_LOST_MEMORY))
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        candidate.narrative.story_flags |=
            STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED;
        if (story_adjust_instability(
                &candidate, DIALOGUE_INSTABILITY_ACCEPT_ARCHIVE) !=
            STORY_RESULT_OK)
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        break;
    case DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE:
        candidate.narrative.story_flags |= STORY_FLAG_ARCHIVE_ERASED;
        if (candidate.narrative.quests[QUEST_LOST_MEMORY].status ==
            QUEST_STATUS_ACTIVE)
        {
            candidate.narrative.quests[QUEST_LOST_MEMORY].status =
                QUEST_STATUS_FAILED;
        }
        if (story_adjust_instability(
                &candidate, DIALOGUE_INSTABILITY_DELETE_ARCHIVE) !=
            STORY_RESULT_OK)
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        break;
    case DIALOGUE_CHOICE_RESTORE_RELAY:
        if (candidate.narrative.quests[QUEST_BROKEN_SIGNAL].status ==
                QUEST_STATUS_INACTIVE &&
            !story_start_quest(&candidate, QUEST_BROKEN_SIGNAL))
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        if (!story_claim_quest_reward(&candidate, QUEST_BROKEN_SIGNAL))
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        candidate.narrative.story_flags |= STORY_FLAG_SIGNAL_REPAIRED;
        if (story_adjust_instability(
                &candidate, DIALOGUE_INSTABILITY_RESTORE_RELAY) !=
            STORY_RESULT_OK)
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        break;
    case DIALOGUE_CHOICE_DECRYPT_MESSAGE:
        if (candidate.narrative.quests[QUEST_UNKNOWN_MESSAGE].status ==
                QUEST_STATUS_INACTIVE &&
            !story_start_quest(&candidate, QUEST_UNKNOWN_MESSAGE))
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        candidate.narrative.story_flags |= STORY_FLAG_MESSAGE_DECODED;
        if (story_adjust_instability(
                &candidate, DIALOGUE_INSTABILITY_DECRYPT_MESSAGE) !=
            STORY_RESULT_OK)
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        break;
    case DIALOGUE_CHOICE_PRESERVE_MESSAGE:
        if (candidate.narrative.quests[QUEST_UNKNOWN_MESSAGE].status ==
                QUEST_STATUS_INACTIVE &&
            !story_start_quest(&candidate, QUEST_UNKNOWN_MESSAGE))
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        candidate.narrative.story_flags |= STORY_FLAG_MESSAGE_PRESERVED;
        if (story_adjust_instability(
                &candidate, DIALOGUE_INSTABILITY_PRESERVE_MESSAGE) !=
            STORY_RESULT_OK)
        {
            return STORY_RESULT_TRANSACTION_FAILED;
        }
        break;
    case DIALOGUE_CHOICE_NONE:
    case DIALOGUE_CHOICE_COUNT:
        return STORY_RESULT_INVALID_CHOICE;
    }

    if (!dialogue_state_is_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }

    *state = candidate;
    return STORY_RESULT_OK;
}

bool story_final_encounter_available(const PersistentState *state)
{
    return state != NULL &&
           state->world.current_map == MAP_DISTORTED_REALITY &&
           dialogue_state_is_valid(state) &&
           final_progression_complete(&state->narrative) &&
           (state->narrative.story_flags &
            (STORY_FLAG_FINAL_ENCOUNTER_STARTED |
             STORY_FLAG_ENDING_TRIGGERED)) == 0;
}

StoryResult story_mark_wired_phantom_defeated(PersistentState *state)
{
    PersistentState candidate;

    if (state == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }
    if ((state->narrative.story_flags &
         STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0)
    {
        return STORY_RESULT_PROGRESS_UNAVAILABLE;
    }
    if ((state->narrative.story_flags &
         STORY_FLAG_WIRED_PHANTOM_DEFEATED) != 0)
    {
        return STORY_RESULT_ALREADY_COMPLETED;
    }

    candidate = *state;
    candidate.narrative.story_flags |= STORY_FLAG_WIRED_PHANTOM_DEFEATED;
    if (!dialogue_state_is_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }

    *state = candidate;
    return STORY_RESULT_OK;
}

StoryResult story_mark_wired_phantom_encounter_started(
    PersistentState *state)
{
    PersistentState candidate;

    if (state == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }
    if ((state->narrative.story_flags &
         STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0)
    {
        return STORY_RESULT_ALREADY_COMPLETED;
    }
    if (state->world.current_map != MAP_WIRED ||
        story_glitch_band(&state->narrative) != GLITCH_BAND_CRITICAL)
    {
        return STORY_RESULT_PROGRESS_UNAVAILABLE;
    }

    candidate = *state;
    candidate.narrative.story_flags |=
        STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED;
    if (!dialogue_state_is_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }

    *state = candidate;
    return STORY_RESULT_OK;
}

StoryResult story_mark_final_encounter_started(PersistentState *state)
{
    PersistentState candidate;

    if (state == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }
    if ((state->narrative.story_flags &
         STORY_FLAG_FINAL_ENCOUNTER_STARTED) != 0)
    {
        return STORY_RESULT_ALREADY_COMPLETED;
    }
    if (!story_final_encounter_available(state))
    {
        return STORY_RESULT_PROGRESS_UNAVAILABLE;
    }

    candidate = *state;
    candidate.narrative.story_flags |= STORY_FLAG_FINAL_ENCOUNTER_STARTED;
    if (!dialogue_state_is_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }

    *state = candidate;
    return STORY_RESULT_OK;
}

StoryResult story_complete_ending(PersistentState *state)
{
    PersistentState candidate;

    if (state == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }
    if ((state->narrative.story_flags & STORY_FLAG_ENDING_TRIGGERED) != 0)
    {
        return STORY_RESULT_ALREADY_COMPLETED;
    }
    if ((state->narrative.story_flags &
         STORY_FLAG_FINAL_ENCOUNTER_STARTED) == 0 ||
        state->world.current_map != MAP_DISTORTED_REALITY ||
        (state->narrative.known_facts &
         STORY_FACT_CYBERNETIC_LAIN_DEFEATED) == 0 ||
        !final_progression_complete(&state->narrative))
    {
        return STORY_RESULT_PROGRESS_UNAVAILABLE;
    }

    candidate = *state;
    candidate.narrative.story_flags |= STORY_FLAG_ENDING_TRIGGERED;
    if (!dialogue_state_is_valid(&candidate))
    {
        return STORY_RESULT_TRANSACTION_FAILED;
    }

    *state = candidate;
    return STORY_RESULT_OK;
}

StoryResult story_get_ending_view(const PersistentState *state,
                                  StoryEndingView *view)
{
    StoryEndingView candidate;

    if (state == NULL || view == NULL)
    {
        return STORY_RESULT_INVALID_ARGUMENT;
    }
    if (!dialogue_state_is_valid(state))
    {
        return STORY_RESULT_INVALID_STATE;
    }
    if ((state->narrative.story_flags & STORY_FLAG_ENDING_TRIGGERED) == 0)
    {
        return STORY_RESULT_PROGRESS_UNAVAILABLE;
    }

    candidate.title = "The Last Unthreading";
    candidate.revelation =
        "Cybernetic Lain was not an intruder from beyond the Wired. "
        "She was a second self assembled from the memories and signals "
        "that had been taken from you.";
    candidate.archive_reflection =
        (state->narrative.story_flags &
         STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) != 0
            ? "You searched the archive and found the pattern in what "
              "was missing. The record gave you evidence, not ownership "
              "of the memories it held."
            : "You erased the archive trace. Its absence is now a boundary "
              "you chose, not an empty space someone else can fill.";
    candidate.relay_reflection =
        "The restored relay carries one final signal outward, then falls "
        "quiet; the path that bound the copy to this world is gone.";
    candidate.message_reflection =
        (state->narrative.story_flags &
         STORY_FLAG_MESSAGE_DECODED) != 0
            ? "You read the message to its end. It held no command, only "
              "the last fragment needed to understand who had been "
              "reconstructed."
            : "You left the message unread. Not every answer must be "
              "opened for its presence to be real.";
    candidate.phantom_reflection =
        "The Wired Phantom was the system's guardian, shaped from your "
        "fear of being copied. When it fell, the path to the replica "
        "opened.";
    candidate.erasure =
        "You understand that neither version can live freely while the "
        "reconstruction keeps claiming your identity. You choose to erase "
        "yourself from this world, ending the cycle rather than leaving "
        "another copy behind. The Wired dims. For the first time, the "
        "silence belongs to you.";
    *view = candidate;
    return STORY_RESULT_OK;
}
