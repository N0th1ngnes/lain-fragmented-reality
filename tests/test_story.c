#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "inventory.h"
#include "story.h"
#include "world.h"

static uint8_t objective_count(QuestId id)
{
    switch (id) {
    case QUEST_LOST_MEMORY:
        return QUEST_LOST_MEMORY_OBJECTIVE_COUNT;
    case QUEST_BROKEN_SIGNAL:
        return QUEST_BROKEN_SIGNAL_OBJECTIVE_COUNT;
    case QUEST_UNKNOWN_MESSAGE:
        return QUEST_UNKNOWN_MESSAGE_OBJECTIVE_COUNT;
    default:
        return 0;
    }
}

static StoryFactId quest_fact(QuestId quest, uint8_t stage)
{
    static const StoryFactId facts[QUEST_COUNT]
        [QUEST_UNKNOWN_MESSAGE_OBJECTIVE_COUNT] = {
        [QUEST_LOST_MEMORY] = {
            STORY_FACT_ID_ABANDONED_ARRIVAL,
            STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED
        },
        [QUEST_BROKEN_SIGNAL] = {
            STORY_FACT_ID_LABYRINTH_FRAGMENT,
            STORY_FACT_ID_MEMORY_PARASITE_DEFEATED
        },
        [QUEST_UNKNOWN_MESSAGE] = {
            STORY_FACT_ID_WIRED_PULSE,
            STORY_FACT_ID_DISTORTED_MEMORY,
            STORY_FACT_ID_DISTORTED_HUMAN_DEFEATED
        }
    };

    assert(quest > QUEST_NONE && quest < QUEST_COUNT);
    assert(stage < objective_count(quest));
    return facts[quest][stage];
}

static uint64_t fact_mask(StoryFactId fact)
{
    switch (fact) {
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

static void initialize_persistent(PersistentState *persistent)
{
    *persistent = (PersistentState){0};
    persistent->player = (PlayerState){
        .name = "Test",
        .base_attributes = {100, 50, 10, 5},
        .current_hp = 100,
        .current_energy = 50,
        .level = 1,
        .experience = 0
    };
    assert(world_init(&persistent->world));
    assert(story_initialize(&persistent->narrative));
    assert(inventory_initialize(&persistent->inventory));
    assert(equipment_initialize(&persistent->equipment));
}

static void set_fact_prefix(NarrativeState *narrative, QuestId quest,
                            uint8_t stage)
{
    for (uint8_t i = 0; i < stage; ++i) {
        narrative->known_facts |= fact_mask(quest_fact(quest, i));
    }
}

static void test_initialization(void)
{
    NarrativeState narrative;

    narrative.instability = UINT8_MAX;
    narrative.story_flags = UINT64_MAX;
    narrative.known_facts = UINT64_MAX;

    assert(story_initialize(&narrative));
    assert(narrative.instability == 0);
    assert(narrative.story_flags == 0);
    assert(narrative.known_facts == 0);
    for (size_t i = 0; i < QUEST_COUNT; ++i) {
        assert(narrative.quests[i].status == QUEST_STATUS_INACTIVE);
        assert(narrative.quests[i].completed_stage == 0);
        assert(!narrative.quests[i].reward_issued);
    }
    assert(story_validate(&narrative));
    assert(!story_initialize(NULL));
}

static void test_glitch_values_and_bands(void)
{
    NarrativeState narrative = {0};

    assert(story_validate(&narrative));
    assert(story_glitch_band(&narrative) == GLITCH_BAND_STABLE);

    narrative.instability = 24;
    assert(story_glitch_band(&narrative) == GLITCH_BAND_STABLE);
    narrative.instability = 25;
    assert(story_glitch_band(&narrative) == GLITCH_BAND_UNSTABLE);
    narrative.instability = 49;
    assert(story_glitch_band(&narrative) == GLITCH_BAND_UNSTABLE);
    narrative.instability = 50;
    assert(story_glitch_band(&narrative) == GLITCH_BAND_DISTORTED);
    narrative.instability = 74;
    assert(story_glitch_band(&narrative) == GLITCH_BAND_DISTORTED);
    narrative.instability = 75;
    assert(story_glitch_band(&narrative) == GLITCH_BAND_CRITICAL);
    narrative.instability = 100;
    assert(story_validate(&narrative));
    assert(story_glitch_band(&narrative) == GLITCH_BAND_CRITICAL);

    narrative.instability = 101;
    assert(!story_validate(&narrative));
    assert(story_glitch_band(&narrative) == GLITCH_BAND_INVALID);
    narrative.instability = UINT8_MAX;
    assert(!story_validate(&narrative));
    assert(story_glitch_band(&narrative) == GLITCH_BAND_INVALID);
    assert(story_glitch_band(NULL) == GLITCH_BAND_INVALID);
}

static void test_story_flag_masks(void)
{
    NarrativeState narrative = {0};

    narrative.story_flags = STORY_FLAG_MESSAGE_DECODED |
                            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED;
    assert(story_validate(&narrative));
    narrative.story_flags = STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED;
    narrative.quests[QUEST_LOST_MEMORY].status = QUEST_STATUS_ACTIVE;
    assert(story_validate(&narrative));
    narrative.story_flags = STORY_FLAGS_KNOWN_MASK;
    assert(!story_validate(&narrative));
    narrative.story_flags = UINT64_C(1) << 63;
    assert(!story_validate(&narrative));

    narrative.story_flags = STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED;
    narrative.quests[QUEST_LOST_MEMORY].status = QUEST_STATUS_ACTIVE;
    assert(story_validate(&narrative));
    narrative.story_flags |= UINT64_C(1) << 63;
    assert(!story_validate(&narrative));

    narrative.story_flags = STORY_FLAG_MESSAGE_DECODED |
                            STORY_FLAG_MESSAGE_PRESERVED;
    assert(!story_validate(&narrative));
}

static void test_known_fact_masks(void)
{
    NarrativeState narrative = {0};

    narrative.known_facts =
        STORY_FACTS_KNOWN_MASK & ~STORY_FACT_CYBERNETIC_LAIN_DEFEATED;
    assert(story_validate(&narrative));
    narrative.known_facts = STORY_FACT_CYBERNETIC_LAIN_DEFEATED;
    assert(!story_validate(&narrative));
    narrative.known_facts = UINT64_C(1) << 63;
    assert(!story_validate(&narrative));

    narrative.known_facts = STORY_FACT_ABANDONED_ARRIVAL;
    assert(story_validate(&narrative));
    narrative.known_facts |= UINT64_C(1) << 63;
    assert(!story_validate(&narrative));
}

static void test_quest_state_validation(void)
{
    NarrativeState narrative = {0};

    assert(story_validate(&narrative));
    for (int id = QUEST_LOST_MEMORY; id < QUEST_COUNT; ++id) {
        QuestId quest_id = (QuestId)id;
        QuestState *quest = &narrative.quests[id];
        uint8_t objectives = objective_count(quest_id);

        assert(objectives > 0);
        quest->status = QUEST_STATUS_ACTIVE;
        quest->completed_stage = 0;
        assert(story_validate(&narrative));

        for (uint8_t stage = 1; stage <= objectives; ++stage) {
            set_fact_prefix(&narrative, quest_id, stage);
            quest->completed_stage = stage;
            assert(story_validate(&narrative));
        }

        quest->status = QUEST_STATUS_COMPLETED;
        quest->reward_issued = true;
        assert(story_validate(&narrative));

        quest->status = QUEST_STATUS_FAILED;
        quest->reward_issued = false;
        quest->completed_stage = objectives;
        assert(story_validate(&narrative));
        quest->reward_issued = true;
        assert(!story_validate(&narrative));
        quest->reward_issued = false;
        quest->completed_stage = (uint8_t)(objectives + 1);
        assert(!story_validate(&narrative));

        quest->status = QUEST_STATUS_INACTIVE;
        quest->completed_stage = 1;
        quest->reward_issued = false;
        assert(!story_validate(&narrative));
        quest->completed_stage = 0;
        assert(story_validate(&narrative));

        quest->status = QUEST_STATUS_COMPLETED;
        quest->reward_issued = false;
        assert(!story_validate(&narrative));
        quest->reward_issued = true;
        quest->completed_stage = (uint8_t)(objectives - 1);
        assert(!story_validate(&narrative));

        quest->status = QUEST_STATUS_ACTIVE;
        quest->completed_stage = (uint8_t)(objectives + 1);
        quest->reward_issued = false;
        assert(!story_validate(&narrative));
        quest->completed_stage = objectives;
        quest->reward_issued = true;
        assert(!story_validate(&narrative));
        quest->completed_stage = (uint8_t)(objectives - 1);
        quest->reward_issued = false;
        assert(!story_validate(&narrative));
        quest->status = (QuestStatus)-1;
        quest->completed_stage = 0;
        quest->reward_issued = false;
        assert(!story_validate(&narrative));
        quest->status = QUEST_STATUS_COUNT;
        assert(!story_validate(&narrative));

        quest->status = QUEST_STATUS_INACTIVE;
        quest->completed_stage = 0;
        assert(story_validate(&narrative));
    }

    narrative.quests[QUEST_NONE].completed_stage = 1;
    assert(!story_validate(&narrative));
    narrative.quests[QUEST_NONE].completed_stage = 0;
    narrative.quests[QUEST_NONE].status = QUEST_STATUS_ACTIVE;
    assert(!story_validate(&narrative));
    narrative.quests[QUEST_NONE].status = QUEST_STATUS_INACTIVE;
    narrative.quests[QUEST_NONE].reward_issued = true;
    assert(!story_validate(&narrative));
}

static void test_facts_before_activation_and_sequential_progression(void)
{
    PersistentState persistent;
    PersistentState first_fact_persistent;
    QuestView view;

    initialize_persistent(&persistent);
    initialize_persistent(&first_fact_persistent);
    assert(story_record_fact(&first_fact_persistent,
                             STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(story_start_quest(&first_fact_persistent, QUEST_LOST_MEMORY));
    assert(first_fact_persistent.narrative.quests[QUEST_LOST_MEMORY]
               .completed_stage == 1);
    assert(story_record_fact(&first_fact_persistent,
                             STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED));
    assert(first_fact_persistent.narrative.quests[QUEST_LOST_MEMORY]
               .completed_stage == 2);

    assert(story_record_fact(&persistent,
                             STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED));
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].completed_stage == 0);
    assert(story_start_quest(&persistent, QUEST_LOST_MEMORY));
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].status ==
           QUEST_STATUS_ACTIVE);
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].completed_stage == 0);
    assert(story_get_quest_view(&persistent, QUEST_LOST_MEMORY, &view));
    assert(view.stage == 0);
    assert(!view.ready_to_complete);
    assert(strcmp(view.current_objective, "Reach the Abandoned City.") == 0);

    assert(story_record_fact(&persistent,
                             STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].completed_stage == 2);
    assert(story_get_quest_view(&persistent, QUEST_LOST_MEMORY, &view));
    assert(view.ready_to_complete);
    assert(strcmp(view.current_objective,
                  "Claim the reward at the archive terminal.") == 0);

    assert(story_record_fact(&persistent,
                             STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].completed_stage == 2);
}

static void test_all_quest_rewards_and_duplicate_prevention(void)
{
    static const ItemId rewards[QUEST_COUNT] = {
        [QUEST_LOST_MEMORY] = ITEM_IDENTITY_FRAGMENT,
        [QUEST_BROKEN_SIGNAL] = ITEM_SIGNAL_SHIELD,
        [QUEST_UNKNOWN_MESSAGE] = ITEM_ENCRYPTED_MESSAGE
    };

    for (int id = QUEST_LOST_MEMORY; id < QUEST_COUNT; ++id) {
        PersistentState persistent;
        QuestView view;
        QuestId quest = (QuestId)id;
        uint8_t objectives = objective_count(quest);
        size_t quantity = 0;

        initialize_persistent(&persistent);
        assert(story_start_quest(&persistent, quest));
        assert(!story_start_quest(&persistent, quest));
        assert(!story_claim_quest_reward(&persistent, quest));
        assert(story_get_quest_view(&persistent, quest, &view));
        assert(view.id == quest);
        assert(view.objective_count == objectives);
        assert(!view.ready_to_complete);

        for (uint8_t stage = 0; stage < objectives; ++stage) {
            assert(story_record_fact(&persistent, quest_fact(quest, stage)));
            assert(persistent.narrative.quests[quest].completed_stage ==
                   (uint8_t)(stage + 1));
            assert(story_get_quest_view(&persistent, quest, &view));
            assert(view.ready_to_complete == (stage + 1 == objectives));
        }

        assert(story_claim_quest_reward(&persistent, quest));
        assert(persistent.narrative.quests[quest].status ==
               QUEST_STATUS_COMPLETED);
        assert(persistent.narrative.quests[quest].reward_issued);
        assert(story_validate(&persistent.narrative));
        assert(inventory_get_quantity(&persistent.inventory, rewards[quest],
                                      &quantity) == INVENTORY_RESULT_OK);
        assert(quantity == 1);
        assert(!story_claim_quest_reward(&persistent, quest));
        assert(inventory_get_quantity(&persistent.inventory, rewards[quest],
                                      &quantity) == INVENTORY_RESULT_OK);
        assert(quantity == 1);
        assert(story_get_quest_view(&persistent, quest, &view));
        assert(!view.ready_to_complete);
        assert(strcmp(view.current_objective, "Quest completed.") == 0);

        assert(story_record_fact(&persistent, quest_fact(quest, 0)));
        assert(persistent.narrative.quests[quest].completed_stage ==
               objectives);
        assert(!story_start_quest(&persistent, quest));
    }
}

static void test_full_inventory_reward_transaction(void)
{
    PersistentState persistent;
    InventoryState inventory_before;
    QuestState quest_before;
    uint64_t known_facts_before;
    uint64_t story_flags_before;

    initialize_persistent(&persistent);
    assert(inventory_add_item(&persistent.inventory, ITEM_MEMORY_FRAGMENT,
                              INVENTORY_SLOT_CAPACITY * ITEM_MAX_STACK) ==
           INVENTORY_RESULT_OK);
    assert(persistent.inventory.slot_count == INVENTORY_SLOT_CAPACITY);
    assert(story_start_quest(&persistent, QUEST_LOST_MEMORY));
    assert(story_record_fact(&persistent, STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(story_record_fact(&persistent,
                             STORY_FACT_ID_STATIC_FRAGMENT_DEFEATED));
    inventory_before = persistent.inventory;
    quest_before = persistent.narrative.quests[QUEST_LOST_MEMORY];
    known_facts_before = persistent.narrative.known_facts;
    story_flags_before = persistent.narrative.story_flags;

    assert(!story_claim_quest_reward(&persistent, QUEST_LOST_MEMORY));
    assert(persistent.inventory.slot_count == inventory_before.slot_count);
    for (size_t i = 0; i < inventory_before.slot_count; ++i) {
        assert(persistent.inventory.slots[i].item_id ==
               inventory_before.slots[i].item_id);
        assert(persistent.inventory.slots[i].quantity ==
               inventory_before.slots[i].quantity);
    }
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].status ==
           quest_before.status);
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].completed_stage ==
           quest_before.completed_stage);
    assert(persistent.narrative.quests[QUEST_LOST_MEMORY].reward_issued ==
           quest_before.reward_issued);
    assert(persistent.narrative.known_facts == known_facts_before);
    assert(persistent.narrative.story_flags == story_flags_before);
    assert(story_validate(&persistent.narrative));
}

static void test_failed_quest_is_terminal(void)
{
    PersistentState persistent;

    initialize_persistent(&persistent);
    assert(story_start_quest(&persistent, QUEST_BROKEN_SIGNAL));
    assert(story_record_fact(&persistent, STORY_FACT_ID_LABYRINTH_FRAGMENT));
    persistent.narrative.quests[QUEST_BROKEN_SIGNAL].status =
        QUEST_STATUS_FAILED;
    assert(story_validate(&persistent.narrative));

    assert(story_record_fact(&persistent,
                             STORY_FACT_ID_MEMORY_PARASITE_DEFEATED));
    assert(persistent.narrative.quests[QUEST_BROKEN_SIGNAL].status ==
           QUEST_STATUS_FAILED);
    assert(persistent.narrative.quests[QUEST_BROKEN_SIGNAL].completed_stage ==
           1);
    assert(!story_start_quest(&persistent, QUEST_BROKEN_SIGNAL));
    assert(!story_claim_quest_reward(&persistent, QUEST_BROKEN_SIGNAL));
}

static void test_invalid_arguments_and_transactionality(void)
{
    PersistentState persistent;
    QuestView view = {0};

    initialize_persistent(&persistent);
    assert(story_record_fact(&persistent, STORY_FACT_ID_RESIDENTIAL_TRACE));
    assert(persistent.narrative.known_facts == STORY_FACT_RESIDENTIAL_TRACE);
    assert(!story_record_fact(NULL, STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(!story_record_fact(&persistent, STORY_FACT_ID_INVALID));
    assert(!story_record_fact(&persistent, (StoryFactId)99));
    assert(!story_start_quest(NULL, QUEST_LOST_MEMORY));
    assert(!story_start_quest(&persistent, QUEST_NONE));
    assert(!story_start_quest(&persistent, QUEST_COUNT));
    assert(!story_start_quest(&persistent, (QuestId)-1));
    assert(!story_claim_quest_reward(NULL, QUEST_LOST_MEMORY));
    assert(!story_claim_quest_reward(&persistent, QUEST_NONE));
    assert(!story_claim_quest_reward(&persistent, (QuestId)99));
    assert(!story_claim_quest_reward(&persistent, (QuestId)-1));
    assert(!story_get_quest_view(NULL, QUEST_LOST_MEMORY, &view));
    assert(!story_get_quest_view(&persistent, QUEST_LOST_MEMORY, NULL));
    assert(!story_get_quest_view(&persistent, QUEST_COUNT, &view));
    assert(!story_get_quest_view(&persistent, (QuestId)-1, &view));

    persistent.narrative.known_facts = UINT64_C(1) << 63;
    assert(!story_record_fact(&persistent, STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(!story_start_quest(&persistent, QUEST_LOST_MEMORY));
    assert(!story_claim_quest_reward(&persistent, QUEST_LOST_MEMORY));
    assert(persistent.narrative.known_facts == (UINT64_C(1) << 63));
}

static bool dialogue_view_has_choice(const DialogueView *view,
                                     DialogueChoiceId choice)
{
    for (size_t i = 0; i < view->choice_count; ++i) {
        if (view->choices[i].id == choice) {
            return true;
        }
    }
    return false;
}

static void assert_narrative_equal(const NarrativeState *left,
                                  const NarrativeState *right)
{
    assert(left->instability == right->instability);
    assert(left->story_flags == right->story_flags);
    assert(left->known_facts == right->known_facts);
    for (size_t i = 0; i < QUEST_COUNT; ++i) {
        assert(left->quests[i].status == right->quests[i].status);
        assert(left->quests[i].completed_stage ==
               right->quests[i].completed_stage);
        assert(left->quests[i].reward_issued ==
               right->quests[i].reward_issued);
    }
}

static void assert_inventory_equal(const InventoryState *left,
                                  const InventoryState *right)
{
    assert(left->slot_count == right->slot_count);
    for (size_t i = 0; i < left->slot_count; ++i) {
        assert(left->slots[i].item_id == right->slots[i].item_id);
        assert(left->slots[i].quantity == right->slots[i].quantity);
    }
}

static void test_instability_adjustment_api(void)
{
    PersistentState persistent;
    PersistentState before;

    initialize_persistent(&persistent);
    persistent.narrative.story_flags = STORY_FLAG_MESSAGE_DECODED;
    persistent.narrative.known_facts = STORY_FACT_RESIDENTIAL_TRACE;
    persistent.world.current_map = MAP_WIRED;
    persistent.world.position = (Position){4, 6};
    assert(inventory_add_item(&persistent.inventory, ITEM_ENERGY_DRINK, 1) ==
           INVENTORY_RESULT_OK);
    before = persistent;

    assert(story_adjust_instability(&persistent, 15) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 15);
    before.narrative.instability = 15;
    assert_narrative_equal(&persistent.narrative, &before.narrative);
    assert(persistent.narrative.story_flags == before.narrative.story_flags);
    assert(persistent.narrative.known_facts == before.narrative.known_facts);
    assert(persistent.world.current_map == before.world.current_map);
    assert(persistent.world.position.x == before.world.position.x);
    assert(persistent.world.position.y == before.world.position.y);
    for (size_t i = 0; i < WORLD_EVENT_COUNT; ++i) {
        assert(persistent.world.triggered_events[i] ==
               before.world.triggered_events[i]);
    }
    for (size_t i = 0; i < WORLD_OBJECT_COUNT; ++i) {
        assert(persistent.world.discovered_objects[i] ==
               before.world.discovered_objects[i]);
        assert(persistent.world.interacted_objects[i] ==
               before.world.interacted_objects[i]);
    }
    assert(strcmp(persistent.player.name, before.player.name) == 0);
    assert(persistent.player.base_attributes.max_hp ==
           before.player.base_attributes.max_hp);
    assert(persistent.player.base_attributes.max_energy ==
           before.player.base_attributes.max_energy);
    assert(persistent.player.base_attributes.attack ==
           before.player.base_attributes.attack);
    assert(persistent.player.base_attributes.defense ==
           before.player.base_attributes.defense);
    assert(persistent.player.current_hp == before.player.current_hp);
    assert(persistent.player.current_energy == before.player.current_energy);
    assert(persistent.player.level == before.player.level);
    assert(persistent.player.experience == before.player.experience);
    for (size_t i = 0; i < EQUIPMENT_SLOT_COUNT; ++i) {
        assert(persistent.equipment.item_ids[i] ==
               before.equipment.item_ids[i]);
    }
    assert_inventory_equal(&persistent.inventory, &before.inventory);

    assert(story_adjust_instability(&persistent, -7) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 8);

    persistent.narrative.instability = 95;
    assert(story_adjust_instability(&persistent, 10) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 100);
    assert(story_glitch_band(&persistent.narrative) == GLITCH_BAND_CRITICAL);

    persistent.narrative.instability = 3;
    assert(story_adjust_instability(&persistent, -10) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 0);

    persistent.narrative.instability = 40;
    assert(story_adjust_instability(&persistent, INT_MAX) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 100);
    assert(story_adjust_instability(&persistent, INT_MIN) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 0);
    assert(story_adjust_instability(&persistent, 0) == STORY_RESULT_OK);
    assert(persistent.narrative.instability == 0);

    persistent.narrative.instability = 101;
    assert(story_adjust_instability(&persistent, 1) ==
           STORY_RESULT_INVALID_STATE);
    assert(persistent.narrative.instability == 101);

    initialize_persistent(&persistent);
    persistent.inventory.slot_count = INVENTORY_SLOT_CAPACITY + 1;
    assert(story_adjust_instability(&persistent, 1) ==
           STORY_RESULT_INVALID_STATE);

    initialize_persistent(&persistent);
    persistent.world.position.x = -1;
    assert(story_adjust_instability(&persistent, 1) ==
           STORY_RESULT_INVALID_STATE);
    assert(story_adjust_instability(NULL, 1) == STORY_RESULT_INVALID_ARGUMENT);
}

static void test_wired_pulse_reaches_critical_once(void)
{
    PersistentState persistent;

    initialize_persistent(&persistent);
    assert(persistent.narrative.instability == 0);
    assert(story_record_fact(&persistent, STORY_FACT_ID_WIRED_PULSE));
    assert(persistent.narrative.instability ==
           STORY_INSTABILITY_WIRED_PULSE);
    assert(story_glitch_band(&persistent.narrative) ==
           GLITCH_BAND_CRITICAL);
    assert(story_record_fact(&persistent, STORY_FACT_ID_WIRED_PULSE));
    assert(persistent.narrative.instability ==
           STORY_INSTABILITY_WIRED_PULSE);
}

static void test_wired_phantom_start_flag_rules(void)
{
    PersistentState persistent;
    const MapDefinition *wired_map;

    initialize_persistent(&persistent);
    wired_map = world_get_map(MAP_WIRED);
    assert(wired_map != NULL);
    persistent.world.current_map = MAP_WIRED;
    persistent.world.position = wired_map->spawn;
    persistent.narrative.instability = 74;

    assert(story_mark_wired_phantom_encounter_started(&persistent) ==
           STORY_RESULT_PROGRESS_UNAVAILABLE);
    assert((persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) == 0);

    persistent.narrative.instability = STORY_INSTABILITY_WIRED_PULSE;
    assert(story_mark_wired_phantom_encounter_started(&persistent) ==
           STORY_RESULT_OK);
    assert((persistent.narrative.story_flags &
            STORY_FLAG_WIRED_PHANTOM_ENCOUNTER_STARTED) != 0);
    assert(story_mark_wired_phantom_encounter_started(&persistent) ==
           STORY_RESULT_ALREADY_COMPLETED);
}

static void test_dialogue_views_are_static_and_read_only(void)
{
    PersistentState persistent;
    NarrativeState narrative_before;
    InventoryState inventory_before;
    NarrativeState relay_narrative_before;
    InventoryState relay_inventory_before;
    DialogueView view;

    initialize_persistent(&persistent);
    narrative_before = persistent.narrative;
    inventory_before = persistent.inventory;

    assert(story_get_dialogue_view(&persistent, DIALOGUE_ARCHIVE_TERMINAL,
                                   &view) == STORY_RESULT_OK);
    assert(view.id == DIALOGUE_ARCHIVE_TERMINAL);
    assert(view.npc_id == NPC_ARCHIVE_ATTENDANT);
    assert(strcmp(view.speaker, "Archive Attendant") == 0);
    assert(view.text != NULL);
    assert(view.choice_count == 2);
    assert(dialogue_view_has_choice(
        &view, DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH));
    assert(dialogue_view_has_choice(
        &view, DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE));

    assert(story_get_dialogue_view(&persistent, DIALOGUE_RELAY_TERMINAL,
                                   &view) == STORY_RESULT_OK);
    assert(view.npc_id == NPC_RELAY_OPERATOR);
    assert(view.choice_count == 0);
    assert(view.choices == NULL);

    assert(story_get_dialogue_view(&persistent, DIALOGUE_UNKNOWN_MESSAGE,
                                   &view) == STORY_RESULT_OK);
    assert(view.npc_id == NPC_UNKNOWN_MESSAGE_SOURCE);
    assert(strcmp(view.speaker, "Unknown Sender") == 0);
    assert(view.choice_count == 2);
    assert(dialogue_view_has_choice(&view, DIALOGUE_CHOICE_DECRYPT_MESSAGE));
    assert(dialogue_view_has_choice(&view, DIALOGUE_CHOICE_PRESERVE_MESSAGE));
    assert_narrative_equal(&persistent.narrative, &narrative_before);
    assert_inventory_equal(&persistent.inventory, &inventory_before);

    assert(story_record_fact(&persistent, STORY_FACT_ID_LABYRINTH_FRAGMENT));
    assert(story_record_fact(&persistent,
                             STORY_FACT_ID_MEMORY_PARASITE_DEFEATED));
    assert(story_start_quest(&persistent, QUEST_BROKEN_SIGNAL));
    relay_narrative_before = persistent.narrative;
    relay_inventory_before = persistent.inventory;
    assert(story_get_dialogue_view(&persistent, DIALOGUE_RELAY_TERMINAL,
                                   &view) == STORY_RESULT_OK);
    assert(view.choice_count == 1);
    assert(dialogue_view_has_choice(&view, DIALOGUE_CHOICE_RESTORE_RELAY));
    assert_narrative_equal(&persistent.narrative, &relay_narrative_before);
    assert_inventory_equal(&persistent.inventory, &relay_inventory_before);

    assert(inventory_add_item(&persistent.inventory, ITEM_MEMORY_FRAGMENT,
                              INVENTORY_SLOT_CAPACITY * ITEM_MAX_STACK) ==
           INVENTORY_RESULT_OK);
    assert(story_get_dialogue_view(&persistent, DIALOGUE_RELAY_TERMINAL,
                                   &view) == STORY_RESULT_OK);
    assert(view.choice_count == 0);
}

static void test_archive_dialogue_outcomes(void)
{
    PersistentState accepted;
    PersistentState erased;
    DialogueView view;

    initialize_persistent(&accepted);
    accepted.narrative.instability = 10;
    assert(story_apply_dialogue_choice(
               &accepted, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) == STORY_RESULT_OK);
    assert((accepted.narrative.story_flags &
            STORY_FLAG_ARCHIVE_SEARCH_ACCEPTED) != 0);
    assert(accepted.narrative.quests[QUEST_LOST_MEMORY].status ==
           QUEST_STATUS_ACTIVE);
    assert(accepted.narrative.instability == 15);
    assert(story_get_dialogue_view(&accepted, DIALOGUE_ARCHIVE_TERMINAL,
                                   &view) == STORY_RESULT_OK);
    assert(view.choice_count == 0);
    assert(story_apply_dialogue_choice(
               &accepted, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) ==
           STORY_RESULT_CHOICE_UNAVAILABLE);

    initialize_persistent(&erased);
    erased.narrative.instability = 50;
    assert(story_start_quest(&erased, QUEST_LOST_MEMORY));
    assert(story_record_fact(&erased, STORY_FACT_ID_ABANDONED_ARRIVAL));
    assert(story_apply_dialogue_choice(
               &erased, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_DELETE_ARCHIVE_TRACE) == STORY_RESULT_OK);
    assert((erased.narrative.story_flags & STORY_FLAG_ARCHIVE_ERASED) != 0);
    assert(erased.narrative.quests[QUEST_LOST_MEMORY].status ==
           QUEST_STATUS_FAILED);
    assert(erased.narrative.quests[QUEST_LOST_MEMORY].completed_stage == 1);
    assert(erased.narrative.instability == 70);
    assert(!story_start_quest(&erased, QUEST_LOST_MEMORY));
}

static void test_relay_dialogue_reward_and_rollback(void)
{
    PersistentState restored;
    PersistentState full;
    NarrativeState narrative_before;
    InventoryState inventory_before;
    size_t quantity = 0;

    initialize_persistent(&restored);
    restored.narrative.instability = 40;
    assert(story_record_fact(&restored, STORY_FACT_ID_LABYRINTH_FRAGMENT));
    assert(story_record_fact(&restored,
                             STORY_FACT_ID_MEMORY_PARASITE_DEFEATED));
    assert(story_apply_dialogue_choice(
               &restored, DIALOGUE_RELAY_TERMINAL,
               DIALOGUE_CHOICE_RESTORE_RELAY) == STORY_RESULT_OK);
    assert((restored.narrative.story_flags & STORY_FLAG_SIGNAL_REPAIRED) != 0);
    assert(restored.narrative.quests[QUEST_BROKEN_SIGNAL].status ==
           QUEST_STATUS_COMPLETED);
    assert(restored.narrative.quests[QUEST_BROKEN_SIGNAL].reward_issued);
    assert(restored.narrative.instability == 25);
    assert(inventory_get_quantity(&restored.inventory, ITEM_SIGNAL_SHIELD,
                                  &quantity) == INVENTORY_RESULT_OK);
    assert(quantity == 1);
    assert(story_apply_dialogue_choice(
               &restored, DIALOGUE_RELAY_TERMINAL,
               DIALOGUE_CHOICE_RESTORE_RELAY) ==
           STORY_RESULT_CHOICE_UNAVAILABLE);

    initialize_persistent(&full);
    full.narrative.instability = 40;
    assert(story_record_fact(&full, STORY_FACT_ID_LABYRINTH_FRAGMENT));
    assert(story_record_fact(&full,
                             STORY_FACT_ID_MEMORY_PARASITE_DEFEATED));
    assert(inventory_add_item(&full.inventory, ITEM_MEMORY_FRAGMENT,
                              INVENTORY_SLOT_CAPACITY * ITEM_MAX_STACK) ==
           INVENTORY_RESULT_OK);
    narrative_before = full.narrative;
    inventory_before = full.inventory;

    assert(story_apply_dialogue_choice(
               &full, DIALOGUE_RELAY_TERMINAL,
               DIALOGUE_CHOICE_RESTORE_RELAY) ==
           STORY_RESULT_TRANSACTION_FAILED);
    assert_narrative_equal(&full.narrative, &narrative_before);
    assert_inventory_equal(&full.inventory, &inventory_before);
}

static void test_message_dialogue_choices_and_clamping(void)
{
    PersistentState decrypted;
    PersistentState preserved;

    initialize_persistent(&decrypted);
    decrypted.narrative.instability = 20;
    assert(story_apply_dialogue_choice(
               &decrypted, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_DECRYPT_MESSAGE) == STORY_RESULT_OK);
    assert((decrypted.narrative.story_flags & STORY_FLAG_MESSAGE_DECODED) != 0);
    assert((decrypted.narrative.story_flags &
            STORY_FLAG_MESSAGE_PRESERVED) == 0);
    assert(decrypted.narrative.instability == 35);
    assert(story_apply_dialogue_choice(
               &decrypted, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_DECRYPT_MESSAGE) ==
           STORY_RESULT_CHOICE_UNAVAILABLE);
    assert(story_apply_dialogue_choice(
               &decrypted, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_PRESERVE_MESSAGE) ==
           STORY_RESULT_CHOICE_UNAVAILABLE);

    initialize_persistent(&preserved);
    preserved.narrative.instability = 40;
    assert(story_apply_dialogue_choice(
               &preserved, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_PRESERVE_MESSAGE) == STORY_RESULT_OK);
    assert((preserved.narrative.story_flags &
            STORY_FLAG_MESSAGE_PRESERVED) != 0);
    assert((preserved.narrative.story_flags &
            STORY_FLAG_MESSAGE_DECODED) == 0);
    assert(preserved.narrative.instability == 30);
    assert(story_apply_dialogue_choice(
               &preserved, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_DECRYPT_MESSAGE) ==
           STORY_RESULT_CHOICE_UNAVAILABLE);
}

static void test_dialogue_instability_clamping(void)
{
    PersistentState high;
    PersistentState low;

    initialize_persistent(&high);
    high.narrative.instability = 98;
    assert(story_apply_dialogue_choice(
               &high, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) == STORY_RESULT_OK);
    assert(high.narrative.instability == 100);

    initialize_persistent(&low);
    low.narrative.instability = 3;
    assert(story_apply_dialogue_choice(
               &low, DIALOGUE_UNKNOWN_MESSAGE,
               DIALOGUE_CHOICE_PRESERVE_MESSAGE) == STORY_RESULT_OK);
    assert(low.narrative.instability == 0);
}

static void test_invalid_dialogue_api_inputs(void)
{
    PersistentState persistent;
    PersistentState invalid_state;
    DialogueView view;

    initialize_persistent(&persistent);
    assert(story_get_dialogue_view(NULL, DIALOGUE_ARCHIVE_TERMINAL, &view) ==
           STORY_RESULT_INVALID_ARGUMENT);
    assert(story_get_dialogue_view(&persistent, DIALOGUE_ARCHIVE_TERMINAL,
                                   NULL) == STORY_RESULT_INVALID_ARGUMENT);
    assert(story_get_dialogue_view(&persistent, (DialogueId)-1, &view) ==
           STORY_RESULT_INVALID_DIALOGUE);
    assert(story_get_dialogue_view(&persistent, DIALOGUE_COUNT, &view) ==
           STORY_RESULT_INVALID_DIALOGUE);
    assert(story_apply_dialogue_choice(
               NULL, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) ==
           STORY_RESULT_INVALID_ARGUMENT);
    assert(story_apply_dialogue_choice(
               &persistent, DIALOGUE_COUNT,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) ==
           STORY_RESULT_INVALID_DIALOGUE);
    assert(story_apply_dialogue_choice(
               &persistent, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_NONE) == STORY_RESULT_INVALID_CHOICE);
    assert(story_apply_dialogue_choice(
               &persistent, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_RESTORE_RELAY) ==
           STORY_RESULT_INVALID_CHOICE);
    assert(story_apply_dialogue_choice(
               &persistent, DIALOGUE_ARCHIVE_TERMINAL,
               (DialogueChoiceId)99) == STORY_RESULT_INVALID_CHOICE);

    invalid_state = persistent;
    invalid_state.narrative.known_facts = UINT64_C(1) << 63;
    assert(story_get_dialogue_view(&invalid_state, DIALOGUE_ARCHIVE_TERMINAL,
                                   &view) == STORY_RESULT_INVALID_STATE);
    assert(story_apply_dialogue_choice(
               &invalid_state, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) ==
           STORY_RESULT_INVALID_STATE);

    invalid_state = persistent;
    invalid_state.player.current_hp = -1;
    assert(story_get_dialogue_view(&invalid_state, DIALOGUE_ARCHIVE_TERMINAL,
                                   &view) == STORY_RESULT_INVALID_STATE);
    assert(story_apply_dialogue_choice(
               &invalid_state, DIALOGUE_ARCHIVE_TERMINAL,
               DIALOGUE_CHOICE_ACCEPT_ARCHIVE_SEARCH) ==
           STORY_RESULT_INVALID_STATE);

    invalid_state = persistent;
    invalid_state.inventory.slot_count = INVENTORY_SLOT_CAPACITY + 1;
    assert(story_get_dialogue_view(&invalid_state, DIALOGUE_ARCHIVE_TERMINAL,
                                   &view) == STORY_RESULT_INVALID_STATE);
}

int main(void)
{
    test_initialization();
    test_glitch_values_and_bands();
    test_story_flag_masks();
    test_known_fact_masks();
    test_quest_state_validation();
    test_facts_before_activation_and_sequential_progression();
    test_all_quest_rewards_and_duplicate_prevention();
    test_full_inventory_reward_transaction();
    test_failed_quest_is_terminal();
    test_invalid_arguments_and_transactionality();
    test_instability_adjustment_api();
    test_wired_pulse_reaches_critical_once();
    test_wired_phantom_start_flag_rules();
    test_dialogue_views_are_static_and_read_only();
    test_archive_dialogue_outcomes();
    test_relay_dialogue_reward_and_rollback();
    test_message_dialogue_choices_and_clamping();
    test_dialogue_instability_clamping();
    test_invalid_dialogue_api_inputs();

    puts("Story state tests passed.");
    return 0;
}
