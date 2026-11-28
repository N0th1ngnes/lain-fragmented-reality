#ifndef LAIN_WORLD_H
#define LAIN_WORLD_H

#include <stdbool.h>
#include <stddef.h>

#include "game_types.h"

#define WORLD_ACTION_MAX_TOUCHED_TILES 2

typedef enum {
    TILE_FLOOR,
    TILE_WALL,
    TILE_RUBBLE,
    TILE_TYPE_COUNT
} TileType;

typedef enum {
    DIRECTION_NORTH,
    DIRECTION_EAST,
    DIRECTION_SOUTH,
    DIRECTION_WEST
} Direction;

typedef enum {
    WORLD_EVENT_ONE_TIME,
    WORLD_EVENT_REPEATABLE
} WorldEventPolicy;

typedef struct {
    Position position;
    WorldObjectId id;
    bool repeatable;
    const char *name;
    const char *message;
} MapObjectDefinition;

typedef struct {
    Position position;
    WorldEventId id;
    WorldEventPolicy policy;
    const char *message;
} MapEventDefinition;

typedef struct {
    Position source;
    MapId destination_map;
    Position destination;
} MapTransitionDefinition;

/*
 * Array-length contracts: terrain contains at least tile_count elements;
 * objects, events, and transitions contain at least object_count, event_count,
 * and transition_count elements respectively when those counts are nonzero.
 */
typedef struct {
    MapId id;
    ZoneId zone;
    size_t width;
    size_t height;
    size_t tile_count;
    const TileType *terrain;
    Position spawn;
    const MapObjectDefinition *objects;
    size_t object_count;
    const MapEventDefinition *events;
    size_t event_count;
    const MapTransitionDefinition *transitions;
    size_t transition_count;
} MapDefinition;

typedef enum {
    WORLD_ACTION_MOVED,
    WORLD_ACTION_TRANSITIONED,
    WORLD_ACTION_INTERACTED,
    WORLD_ACTION_BLOCKED,
    WORLD_ACTION_NO_OBJECT,
    WORLD_ACTION_ALREADY_USED,
    WORLD_ACTION_INVALID_STATE
} WorldActionStatus;

typedef enum {
    WORLD_FAILURE_NONE,
    WORLD_FAILURE_BOUNDARY,
    WORLD_FAILURE_IMPASSABLE_TERRAIN,
    WORLD_FAILURE_INVALID_DIRECTION,
    WORLD_FAILURE_INVALID_MAP,
    WORLD_FAILURE_INVALID_POSITION,
    WORLD_FAILURE_INVALID_TRANSITION,
    WORLD_FAILURE_INVALID_EVENT,
    WORLD_FAILURE_INVALID_OBJECT
} WorldActionFailure;

typedef struct {
    WorldActionStatus status;
    WorldActionFailure failure;
    size_t event_count;
    WorldEventId event_ids[WORLD_ACTION_MAX_TOUCHED_TILES];
    size_t discovered_object_count;
    WorldObjectId discovered_object_ids[WORLD_ACTION_MAX_TOUCHED_TILES];
    /* Used only for INTERACTED and ALREADY_USED results. */
    WorldObjectId object_id;
    /* Set only when status is TRANSITIONED. */
    MapId destination_map;
    ZoneId destination_zone;
} WorldActionResult;

bool world_init(WorldState *world);
const MapDefinition *world_get_map(MapId id);
const char *world_zone_name(ZoneId zone);
bool world_get_tile(const MapDefinition *map, Position position, TileType *tile);
const MapObjectDefinition *world_get_object_at(const MapDefinition *map,
                                               Position position);
const MapEventDefinition *world_get_event_at(const MapDefinition *map,
                                             Position position);
const MapTransitionDefinition *world_get_transition_at(
    const MapDefinition *map, Position position);
const MapObjectDefinition *world_get_object_by_id(WorldObjectId id);
const MapEventDefinition *world_get_event_by_id(WorldEventId id);
bool world_tile_is_passable(TileType tile);
bool world_validate_map(const MapDefinition *map);
bool world_validate_catalog(void);
bool world_state_validate(const WorldState *world);
WorldActionResult world_move(WorldState *world, Direction direction);
WorldActionResult world_interact(WorldState *world);

#endif
