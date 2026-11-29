#ifndef LAIN_GAME_TYPES_H
#define LAIN_GAME_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PLAYER_NAME_CAPACITY 32
#define INVENTORY_SLOT_CAPACITY 20
#define ITEM_MAX_STACK 99
#define PLAYER_LEVEL_MAX 5

// where are we on map

typedef struct {
    int x;
    int y;
} Position;

// just mc ( main character ) stats

typedef struct {
    int max_hp;
    int max_energy;
    int attack;
    int defense;
} BaseAttributes;

typedef BaseAttributes EffectiveAttributes;

// current stats of mc

typedef struct {
    char name[PLAYER_NAME_CAPACITY];
    BaseAttributes base_attributes;
    int current_hp;
    int current_energy;
    unsigned int level;
    uint32_t experience;
} PlayerState;

// is all my enemies listed, none is non-enemy place at map

typedef enum {
    ENEMY_NONE = 0,
    ENEMY_STATIC_FRAGMENT,
    ENEMY_LOST_SIGNAL,
    ENEMY_MEMORY_PARASITE,
    ENEMY_DISTORTED_HUMAN,
    ENEMY_WIRED_PHANTOM,
    ENEMY_CYBERNETIC_LAIN,
    ENEMY_COUNT
} EnemyId;

//  list of abilities as well

typedef enum {
    ABILITY_NONE = 0,
    ABILITY_SIGNAL_PULSE,
    ABILITY_FIREWALL,
    ABILITY_DATA_RECOVERY,
    ABILITY_GLITCH,
    ABILITY_REALITY_DISTORTION,
    ABILITY_COUNT
} AbilityId;

// all the items you can get in game

typedef enum {
    ITEM_NONE = 0,
    ITEM_MEDICAL_KIT,
    ITEM_SMALL_MEDICAL_PACK,
    ITEM_ENERGY_DRINK,
    ITEM_DATA_RECOVERY,
    ITEM_CONSCIOUSNESS_STABILIZER,
    ITEM_INSULATED_SUIT,
    ITEM_PROTECTIVE_JACKET,
    ITEM_DIGITAL_AMULET,
    ITEM_REINFORCED_GLOVES,
    ITEM_SIGNAL_SHIELD,
    ITEM_MEMORY_FRAGMENT,
    ITEM_DAMAGED_FLOPPY_DISK,
    ITEM_UNKNOWN_FILE,
    ITEM_ENCRYPTED_MESSAGE,
    ITEM_IDENTITY_FRAGMENT,
    ITEM_COUNT
} ItemId;

// it's for inventory so i can more easily manage them later

typedef enum {
    ITEM_CATEGORY_CONSUMABLE,
    ITEM_CATEGORY_EQUIPMENT,
    ITEM_CATEGORY_DATA,
    ITEM_CATEGORY_COUNT
} ItemCategory;

// for mc to have equipment,i've implemented just 3 slots

typedef enum {
    EQUIPMENT_SLOT_NONE = -1,
    EQUIPMENT_SLOT_BODY = 0,
    EQUIPMENT_SLOT_ACCESSORY,
    EQUIPMENT_SLOT_HANDS,
    EQUIPMENT_SLOT_COUNT
} EquipmentSlot;

// how much of item we have in inventory

typedef struct {
    ItemId item_id;
    size_t quantity;
} InventorySlot;

// like how much slots we have right now

typedef struct {
    InventorySlot slots[INVENTORY_SLOT_CAPACITY];
    size_t slot_count;
} InventoryState;

// which equipment we wear rn

typedef struct {
    ItemId item_ids[EQUIPMENT_SLOT_COUNT];
} EquipmentState;

// locations 

typedef enum {
    MAP_INVALID = -1,
    MAP_RESIDENTIAL_DISTRICT = 0,
    MAP_ABANDONED_CITY,
    MAP_DIGITAL_LABYRINTH,
    MAP_WIRED,
    MAP_DISTORTED_REALITY,
    MAP_COUNT
} MapId;

// zones

typedef enum {
    ZONE_INVALID = -1,
    ZONE_RESIDENTIAL_DISTRICT = 0,
    ZONE_ABANDONED_CITY,
    ZONE_DIGITAL_LABYRINTH,
    ZONE_WIRED,
    ZONE_DISTORTED_REALITY,
    ZONE_COUNT
} ZoneId;

// those are terminals at every location

typedef enum {
    WORLD_OBJECT_NONE = 0,
    WORLD_OBJECT_RESIDENTIAL_TERMINAL,
    WORLD_OBJECT_ABANDONED_TERMINAL,
    WORLD_OBJECT_LABYRINTH_TERMINAL,
    WORLD_OBJECT_WIRED_TERMINAL,
    WORLD_OBJECT_DISTORTED_TERMINAL,
    WORLD_OBJECT_COUNT
} WorldObjectId;

// events caused by terminals

typedef enum {
    WORLD_EVENT_NONE = 0,
    WORLD_EVENT_RESIDENTIAL_TRACE,
    WORLD_EVENT_RESIDENTIAL_GATE,
    WORLD_EVENT_ABANDONED_ARRIVAL,
    WORLD_EVENT_ABANDONED_TRACE,
    WORLD_EVENT_LABYRINTH_FRAGMENT,
    WORLD_EVENT_WIRED_PULSE,
    WORLD_EVENT_DISTORTED_MEMORY,
    WORLD_EVENT_COUNT
} WorldEventId;

// it helps for saves

typedef struct {
    MapId current_map;
    Position position;
    bool triggered_events[WORLD_EVENT_COUNT];
    bool discovered_objects[WORLD_OBJECT_COUNT];
    bool interacted_objects[WORLD_OBJECT_COUNT];
} WorldState;

// actually helps with saves too, but also i've made quest track menu as well

typedef enum {
    QUEST_NONE = 0,
    QUEST_LOST_MEMORY = 1,
    QUEST_BROKEN_SIGNAL = 2,
    QUEST_UNKNOWN_MESSAGE = 3,
    QUEST_COUNT = 4
} QuestId;

// for quest menu so you can see which quests you've completed

typedef enum {
    QUEST_STATUS_INACTIVE = 0,
    QUEST_STATUS_ACTIVE = 1,
    QUEST_STATUS_COMPLETED = 2,
    QUEST_STATUS_FAILED = 3,
    QUEST_STATUS_COUNT = 4
} QuestStatus;

typedef struct {
    QuestStatus status;
    uint8_t completed_stage;
    bool reward_issued;
} QuestState;

typedef struct {
    uint8_t instability;
    uint64_t story_flags;
    uint64_t known_facts;
    QuestState quests[QUEST_COUNT];
} NarrativeState;

// for echo mechanic

typedef struct {
    uint64_t memories;
} EchoState;

// current game state ( for saves mostly )

typedef struct {
    PlayerState player;
    WorldState world;
    InventoryState inventory;
    EquipmentState equipment;
    NarrativeState narrative;
} PersistentState;

// for different game windows

typedef enum {
    GAME_MODE_MAIN_MENU,
    GAME_MODE_EXPLORATION,
    GAME_MODE_INVENTORY,
    GAME_MODE_EQUIPMENT,
    GAME_MODE_COMBAT,
    GAME_MODE_COMBAT_ABILITIES,
    GAME_MODE_COMBAT_ITEMS,
    GAME_MODE_EXIT,
    GAME_MODE_DIALOGUE,
    GAME_MODE_QUEST_LOG,
    GAME_MODE_SAVE_LOAD
} GameMode;

// all inputs game provides

typedef enum {
    INPUT_ACTION_INVALID,
    INPUT_ACTION_START_NEW_GAME,
    INPUT_ACTION_EXIT,
    INPUT_ACTION_MOVE_UP,
    INPUT_ACTION_MOVE_LEFT,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_INTERACT,
    INPUT_ACTION_RETURN_TO_MENU,
    INPUT_ACTION_OPEN_INVENTORY,
    INPUT_ACTION_OPEN_EQUIPMENT,
    INPUT_ACTION_NEXT_SELECTION,
    INPUT_ACTION_PREVIOUS_SELECTION,
    INPUT_ACTION_INSPECT_ITEM,
    INPUT_ACTION_USE_ITEM,
    INPUT_ACTION_EQUIP_ITEM,
    INPUT_ACTION_UNEQUIP_ITEM,
    INPUT_ACTION_COMBAT_ATTACK,
    INPUT_ACTION_OPEN_ABILITIES,
    INPUT_ACTION_ESCAPE_COMBAT,
    INPUT_ACTION_USE_ABILITY,
    INPUT_ACTION_CLAIM_COMBAT_REWARD,
    INPUT_ACTION_OPEN_QUEST_LOG,
    INPUT_ACTION_OPEN_SAVE_LOAD,
    INPUT_ACTION_SAVE_GAME,
    INPUT_ACTION_LOAD_GAME
} InputAction;

//  how encounter ended

typedef enum {
    COMBAT_OUTCOME_NOT_STARTED,
    COMBAT_OUTCOME_ACTIVE,
    COMBAT_OUTCOME_VICTORY,
    COMBAT_OUTCOME_DEFEAT,
    COMBAT_OUTCOME_ESCAPED
} CombatOutcome;

// those are for combat system

typedef struct {
    EnemyId enemy_id;
    int current_hp;
} EnemyState;

typedef struct {
    int defense_bonus;
    unsigned int turns_remaining;
} TimedDefense;

typedef struct {
    int attack_penalty;
    unsigned int turns_remaining;
} TimedWeakness;

typedef struct {
    CombatOutcome outcome;
    EnemyState enemy;
    TimedDefense player_defense;
    TimedWeakness enemy_weakness;
    bool enemy_turn_pending;
    bool reward_claimed;
    unsigned int enemy_turn_count;
} CombatState;

// just game state

typedef struct {
    GameMode mode;
    PersistentState persistent;
    CombatState combat;
    EchoState echo;
} GameState;

#endif
