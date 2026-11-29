// All functions and structures explained in corrisponding header file !!!

#include <limits.h>

#include "world.h"

#define INITIAL_MAP_WIDTH 12
#define INITIAL_MAP_HEIGHT 12
#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#define W TILE_WALL
#define F TILE_FLOOR
#define R TILE_RUBBLE

#define ROW_WALL W, W, W, W, W, W, W, W, W, W, W, W
#define ROW_OPEN W, F, F, F, F, F, F, F, F, F, F, W
#define ROW_GATE_W F, F, F, F, F, F, F, F, F, F, F, W
#define ROW_GATE_E W, F, F, F, F, F, F, F, F, F, F, F
#define ROW_GATE_W_E F, F, F, F, F, F, F, F, F, F, F, F
#define ROW_GATE_S W, W, W, W, W, F, W, W, W, W, W, W
#define ROW_GATE_N W, W, W, W, W, F, W, W, W, W, W, W

// those are locations from map 

static const TileType residential_terrain[] = {
    ROW_WALL,
    ROW_OPEN,
    W, F, F, R, F, F, F, F, R, F, F, W,
    W, F, W, W, F, F, F, F, F, F, F, W,
    W, F, F, F, F, R, F, F, F, F, F, W,
    ROW_GATE_E,
    W, F, F, F, R, R, R, F, F, F, F, W,
    W, F, F, F, R, F, R, F, F, F, F, W,
    ROW_OPEN,
    W, F, F, F, F, R, F, F, F, F, F, W,
    ROW_OPEN,
    ROW_WALL};

static const TileType abandoned_terrain[] = {
    ROW_WALL,
    W, F, R, F, F, F, F, R, F, F, F, W,
    W, F, R, W, W, F, F, F, F, F, F, W,
    ROW_OPEN,
    W, F, F, F, R, F, F, R, F, F, F, W,
    ROW_GATE_W,
    W, F, F, F, R, R, F, F, F, F, F, W,
    ROW_GATE_E,
    W, F, R, F, F, F, F, W, W, F, F, F,
    ROW_OPEN,
    W, F, F, F, R, F, F, F, R, F, F, W,
    ROW_WALL};

static const TileType labyrinth_terrain[] = {
    ROW_WALL,
    ROW_OPEN,
    W, F, W, W, W, F, F, F, W, F, F, W,
    W, F, F, F, W, F, W, F, W, F, F, W,
    ROW_GATE_E,
    W, F, W, F, W, F, W, F, W, F, W, W,
    W, F, W, F, F, F, W, F, F, F, F, W,
    W, F, W, W, W, F, W, W, W, W, F, W,
    ROW_GATE_W_E,
    W, F, F, F, W, F, F, F, W, F, F, W,
    ROW_OPEN,
    ROW_WALL};

static const TileType wired_terrain[] = {
    ROW_WALL,
    ROW_OPEN,
    W, F, R, F, F, F, R, F, F, R, F, W,
    W, F, F, F, R, F, F, F, R, F, F, W,
    ROW_GATE_W,
    W, F, F, R, F, F, F, R, F, F, F, W,
    ROW_OPEN,
    W, F, R, F, F, R, F, F, F, R, F, W,
    W, F, F, F, R, F, R, F, F, F, F, W,
    ROW_OPEN,
    ROW_OPEN,
    ROW_GATE_S};

static const TileType distorted_terrain[] = {
    ROW_GATE_N,
    W, F, R, F, F, W, F, F, R, F, F, W,
    W, F, F, W, F, F, R, F, F, W, F, W,
    ROW_OPEN,
    W, F, W, F, R, F, F, W, F, F, F, W,
    W, R, F, F, F, W, F, F, F, R, F, W,
    ROW_OPEN,
    W, F, F, R, W, F, F, R, F, F, W, W,
    W, F, R, F, F, F, W, F, R, F, F, W,
    ROW_OPEN,
    ROW_OPEN,
    ROW_WALL};

static const MapObjectDefinition residential_objects[] = {
    {{4, 4},
     WORLD_OBJECT_RESIDENTIAL_TERMINAL,
     true,
     "Transit terminal",
     "A dormant transit terminal hums beneath the static."}};

static const MapObjectDefinition abandoned_objects[] = {
    {{3, 3},
     WORLD_OBJECT_ABANDONED_TERMINAL,
     false,
     "Broken terminal",
     "The terminal repeats a signal with no sender."}};

static const MapObjectDefinition labyrinth_objects[] = {
    {{5, 6},
     WORLD_OBJECT_LABYRINTH_TERMINAL,
     true,
     "Pattern node",
     "The node rearranges the same pattern each time."}};

static const MapObjectDefinition wired_objects[] = {
    {{7, 3},
     WORLD_OBJECT_WIRED_TERMINAL,
     true,
     "Relay point",
     "A relay answers with a fragment of distant noise."}};

static const MapObjectDefinition distorted_objects[] = {
    {{5, 7},
     WORLD_OBJECT_DISTORTED_TERMINAL,
     false,
     "Memory surface",
     "Your reflection moves a moment after you do."}};

static const MapEventDefinition residential_events[] = {
    {{4, 4},
     WORLD_EVENT_RESIDENTIAL_TRACE,
     WORLD_EVENT_ONE_TIME,
     "A line of text appears beneath the static."},
    {{11, 5},
     WORLD_EVENT_RESIDENTIAL_GATE,
     WORLD_EVENT_REPEATABLE,
     "A thin signal leaks through the district boundary."}};

static const MapEventDefinition abandoned_events[] = {
    {{1, 5},
     WORLD_EVENT_ABANDONED_ARRIVAL,
     WORLD_EVENT_ONE_TIME,
     "The city answers your arrival with a familiar tone."},
    {{5, 5},
     WORLD_EVENT_ABANDONED_TRACE,
     WORLD_EVENT_REPEATABLE,
     "A streetlight flickers in a pattern."}};

static const MapEventDefinition labyrinth_events[] = {
    {{8, 4},
     WORLD_EVENT_LABYRINTH_FRAGMENT,
     WORLD_EVENT_ONE_TIME,
     "The corridor folds around a broken sequence."}};

static const MapEventDefinition wired_events[] = {
    {{7, 7},
     WORLD_EVENT_WIRED_PULSE,
     WORLD_EVENT_REPEATABLE,
     "A pulse arrives before it is sent."}};

static const MapEventDefinition distorted_events[] = {
    {{5, 6},
     WORLD_EVENT_DISTORTED_MEMORY,
     WORLD_EVENT_ONE_TIME,
     "A memory appears where the road should be."}};

static const MapTransitionDefinition residential_transitions[] = {
    {{11, 5}, MAP_ABANDONED_CITY, {1, 5}}};

static const MapTransitionDefinition abandoned_transitions[] = {
    {{0, 5}, MAP_RESIDENTIAL_DISTRICT, {10, 5}},
    {{11, 8}, MAP_DIGITAL_LABYRINTH, {1, 8}}};

static const MapTransitionDefinition labyrinth_transitions[] = {
    {{0, 8}, MAP_ABANDONED_CITY, {10, 8}},
    {{11, 4}, MAP_WIRED, {1, 4}}};

static const MapTransitionDefinition wired_transitions[] = {
    {{0, 4}, MAP_DIGITAL_LABYRINTH, {10, 4}},
    {{5, 11}, MAP_DISTORTED_REALITY, {5, 2}}};

static const MapTransitionDefinition distorted_transitions[] = {
    {{5, 0}, MAP_WIRED, {5, 10}}};

static const MapDefinition maps[MAP_COUNT] = {
    {MAP_RESIDENTIAL_DISTRICT,
     ZONE_RESIDENTIAL_DISTRICT,
     INITIAL_MAP_WIDTH,
     INITIAL_MAP_HEIGHT,
     ARRAY_COUNT(residential_terrain),
     residential_terrain,
     {2, 2},
     residential_objects,
     ARRAY_COUNT(residential_objects),
     residential_events,
     ARRAY_COUNT(residential_events),
     residential_transitions,
     ARRAY_COUNT(residential_transitions)},
    {MAP_ABANDONED_CITY,
     ZONE_ABANDONED_CITY,
     INITIAL_MAP_WIDTH,
     INITIAL_MAP_HEIGHT,
     ARRAY_COUNT(abandoned_terrain),
     abandoned_terrain,
     {1, 5},
     abandoned_objects,
     ARRAY_COUNT(abandoned_objects),
     abandoned_events,
     ARRAY_COUNT(abandoned_events),
     abandoned_transitions,
     ARRAY_COUNT(abandoned_transitions)},
    {MAP_DIGITAL_LABYRINTH,
     ZONE_DIGITAL_LABYRINTH,
     INITIAL_MAP_WIDTH,
     INITIAL_MAP_HEIGHT,
     ARRAY_COUNT(labyrinth_terrain),
     labyrinth_terrain,
     {1, 8},
     labyrinth_objects,
     ARRAY_COUNT(labyrinth_objects),
     labyrinth_events,
     ARRAY_COUNT(labyrinth_events),
     labyrinth_transitions,
     ARRAY_COUNT(labyrinth_transitions)},
    {MAP_WIRED,
     ZONE_WIRED,
     INITIAL_MAP_WIDTH,
     INITIAL_MAP_HEIGHT,
     ARRAY_COUNT(wired_terrain),
     wired_terrain,
     {1, 4},
     wired_objects,
     ARRAY_COUNT(wired_objects),
     wired_events,
     ARRAY_COUNT(wired_events),
     wired_transitions,
     ARRAY_COUNT(wired_transitions)},
    {MAP_DISTORTED_REALITY,
     ZONE_DISTORTED_REALITY,
     INITIAL_MAP_WIDTH,
     INITIAL_MAP_HEIGHT,
     ARRAY_COUNT(distorted_terrain),
     distorted_terrain,
     {5, 2},
     distorted_objects,
     ARRAY_COUNT(distorted_objects),
     distorted_events,
     ARRAY_COUNT(distorted_events),
     distorted_transitions,
     ARRAY_COUNT(distorted_transitions)}};

#undef W
#undef F
#undef R
#undef ROW_WALL
#undef ROW_OPEN
#undef ROW_GATE_W
#undef ROW_GATE_E
#undef ROW_GATE_W_E
#undef ROW_GATE_S
#undef ROW_GATE_N

static bool map_id_is_valid(MapId id)
{
    return id >= 0 && id < MAP_COUNT;
}

static bool zone_id_is_valid(ZoneId zone)
{
    return zone >= 0 && zone < ZONE_COUNT;
}

static bool event_id_is_valid(WorldEventId id)
{
    return id > WORLD_EVENT_NONE && id < WORLD_EVENT_COUNT;
}

static bool object_id_is_valid(WorldObjectId id)
{
    return id > WORLD_OBJECT_NONE && id < WORLD_OBJECT_COUNT;
}

static bool map_storage_is_valid(const MapDefinition *map)
{
    size_t expected_tile_count;

    if (map == NULL || map->width == 0 || map->height == 0 ||
        map->terrain == NULL)
    {
        return false;
    }

    if (map->width > (size_t)-1 / map->height)
    {
        return false;
    }

    expected_tile_count = map->width * map->height;
    if (expected_tile_count != map->tile_count)
    {
        return false;
    }

    if (map->width - 1 > (size_t)INT_MAX ||
        map->height - 1 > (size_t)INT_MAX)
    {
        return false;
    }

    return true;
}

static bool position_is_in_bounds(const MapDefinition *map, Position position)
{
    return map_storage_is_valid(map) &&
           position.x >= 0 && position.y >= 0 &&
           (size_t)position.x < map->width &&
           (size_t)position.y < map->height;
}

static bool map_position_is_passable(const MapDefinition *map, Position position)
{
    TileType tile;

    return world_get_tile(map, position, &tile) &&
           world_tile_is_passable(tile);
}

static bool same_position(Position left, Position right)
{
    return left.x == right.x && left.y == right.y;
}

static WorldActionResult make_world_result(WorldActionStatus status,
                                           WorldActionFailure failure)
{
    WorldActionResult result = {0};

    result.status = status;
    result.failure = failure;
    result.object_id = WORLD_OBJECT_NONE;
    result.destination_map = MAP_INVALID;
    result.destination_zone = ZONE_INVALID;
    return result;
}

const MapDefinition *world_get_map(MapId id)
{
    if (!map_id_is_valid(id))
    {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_COUNT(maps); ++i)
    {
        if (maps[i].id == id)
        {
            return &maps[i];
        }
    }

    return NULL;
}

const MapObjectDefinition *world_get_object_at(const MapDefinition *map,
                                               Position position)
{
    if (!position_is_in_bounds(map, position) ||
        (map->object_count > 0 && map->objects == NULL))
    {
        return NULL;
    }

    for (size_t i = 0; i < map->object_count; ++i)
    {
        if (same_position(map->objects[i].position, position))
        {
            return &map->objects[i];
        }
    }

    return NULL;
}

const MapEventDefinition *world_get_event_at(const MapDefinition *map,
                                             Position position)
{
    if (!position_is_in_bounds(map, position) ||
        (map->event_count > 0 && map->events == NULL))
    {
        return NULL;
    }

    for (size_t i = 0; i < map->event_count; ++i)
    {
        if (same_position(map->events[i].position, position))
        {
            return &map->events[i];
        }
    }

    return NULL;
}

const MapTransitionDefinition *world_get_transition_at(
    const MapDefinition *map, Position position)
{
    if (!position_is_in_bounds(map, position) ||
        (map->transition_count > 0 && map->transitions == NULL))
    {
        return NULL;
    }

    for (size_t i = 0; i < map->transition_count; ++i)
    {
        if (same_position(map->transitions[i].source, position))
        {
            return &map->transitions[i];
        }
    }

    return NULL;
}

const MapObjectDefinition *world_get_object_by_id(WorldObjectId id)
{
    if (!object_id_is_valid(id))
    {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_COUNT(maps); ++i)
    {
        for (size_t j = 0; j < maps[i].object_count; ++j)
        {
            if (maps[i].objects[j].id == id)
            {
                return &maps[i].objects[j];
            }
        }
    }

    return NULL;
}

const MapEventDefinition *world_get_event_by_id(WorldEventId id)
{
    if (!event_id_is_valid(id))
    {
        return NULL;
    }

    for (size_t i = 0; i < ARRAY_COUNT(maps); ++i)
    {
        for (size_t j = 0; j < maps[i].event_count; ++j)
        {
            if (maps[i].events[j].id == id)
            {
                return &maps[i].events[j];
            }
        }
    }

    return NULL;
}

const char *world_zone_name(ZoneId zone)
{
    switch (zone)
    {
    case ZONE_RESIDENTIAL_DISTRICT:
        return "Residential District";
    case ZONE_ABANDONED_CITY:
        return "Abandoned City";
    case ZONE_DIGITAL_LABYRINTH:
        return "Digital Labyrinth";
    case ZONE_WIRED:
        return "Wired";
    case ZONE_DISTORTED_REALITY:
        return "Distorted Reality";
    default:
        return NULL;
    }
}

bool world_get_tile(const MapDefinition *map, Position position, TileType *tile)
{
    size_t index;

    if (tile == NULL || !position_is_in_bounds(map, position))
    {
        return false;
    }

    index = (size_t)position.y * map->width + (size_t)position.x;
    if (map->terrain[index] < TILE_FLOOR ||
        map->terrain[index] >= TILE_TYPE_COUNT)
    {
        return false;
    }

    *tile = map->terrain[index];
    return true;
}

bool world_tile_is_passable(TileType tile)
{
    return tile == TILE_FLOOR || tile == TILE_RUBBLE;
}

bool world_validate_map(const MapDefinition *map)
{
    bool seen_objects[WORLD_OBJECT_COUNT] = {false};
    bool seen_events[WORLD_EVENT_COUNT] = {false};

    if (!map_storage_is_valid(map) ||
        !map_id_is_valid(map->id) ||
        !zone_id_is_valid(map->zone) ||
        !world_zone_name(map->zone) ||
        !map_position_is_passable(map, map->spawn))
    {
        return false;
    }

    if ((map->object_count > 0 && map->objects == NULL) ||
        (map->event_count > 0 && map->events == NULL) ||
        (map->transition_count > 0 && map->transitions == NULL))
    {
        return false;
    }

    for (size_t i = 0; i < map->tile_count; ++i)
    {
        if (map->terrain[i] < TILE_FLOOR ||
            map->terrain[i] >= TILE_TYPE_COUNT)
        {
            return false;
        }
    }

    for (size_t i = 0; i < map->object_count; ++i)
    {
        const MapObjectDefinition *object = &map->objects[i];

        if (!object_id_is_valid(object->id) ||
            seen_objects[object->id] ||
            object->name == NULL ||
            object->message == NULL ||
            !map_position_is_passable(map, object->position))
        {
            return false;
        }
        seen_objects[object->id] = true;

        for (size_t j = i + 1; j < map->object_count; ++j)
        {
            if (same_position(object->position, map->objects[j].position))
            {
                return false;
            }
        }
    }

    for (size_t i = 0; i < map->event_count; ++i)
    {
        const MapEventDefinition *event = &map->events[i];

        if (!event_id_is_valid(event->id) ||
            seen_events[event->id] ||
            (event->policy != WORLD_EVENT_ONE_TIME &&
             event->policy != WORLD_EVENT_REPEATABLE) ||
            event->message == NULL ||
            !map_position_is_passable(map, event->position))
        {
            return false;
        }
        seen_events[event->id] = true;

        for (size_t j = i + 1; j < map->event_count; ++j)
        {
            if (same_position(event->position, map->events[j].position))
            {
                return false;
            }
        }
    }

    for (size_t i = 0; i < map->transition_count; ++i)
    {
        const MapTransitionDefinition *transition = &map->transitions[i];

        if (!map_id_is_valid(transition->destination_map) ||
            transition->destination.x < 0 ||
            transition->destination.y < 0 ||
            !map_position_is_passable(map, transition->source))
        {
            return false;
        }

        for (size_t j = i + 1; j < map->transition_count; ++j)
        {
            if (same_position(transition->source,
                              map->transitions[j].source))
            {
                return false;
            }
        }
    }

    return true;
}

bool world_validate_catalog(void)
{
    bool seen_maps[MAP_COUNT] = {false};
    bool seen_zones[ZONE_COUNT] = {false};
    bool seen_objects[WORLD_OBJECT_COUNT] = {false};
    bool seen_events[WORLD_EVENT_COUNT] = {false};

    for (size_t i = 0; i < ARRAY_COUNT(maps); ++i)
    {
        const MapDefinition *map = &maps[i];

        if (!world_validate_map(map) || seen_maps[map->id])
        {
            return false;
        }
        seen_maps[map->id] = true;
        seen_zones[map->zone] = true;

        for (size_t j = 0; j < map->object_count; ++j)
        {
            WorldObjectId id = map->objects[j].id;

            if (!object_id_is_valid(id) || seen_objects[id])
            {
                return false;
            }
            seen_objects[id] = true;
        }

        for (size_t j = 0; j < map->event_count; ++j)
        {
            WorldEventId id = map->events[j].id;

            if (!event_id_is_valid(id) || seen_events[id])
            {
                return false;
            }
            seen_events[id] = true;
        }
    }

    for (size_t i = 0; i < MAP_COUNT; ++i)
    {
        if (!seen_maps[i])
        {
            return false;
        }
    }

    for (size_t i = 0; i < ZONE_COUNT; ++i)
    {
        if (!seen_zones[i])
        {
            return false;
        }
    }

    for (size_t i = 0; i < ARRAY_COUNT(maps); ++i)
    {
        const MapDefinition *map = &maps[i];

        for (size_t j = 0; j < map->transition_count; ++j)
        {
            const MapTransitionDefinition *transition =
                &map->transitions[j];
            const MapDefinition *destination =
                world_get_map(transition->destination_map);

            if (destination == NULL ||
                !map_position_is_passable(destination,
                                          transition->destination) ||
                world_get_transition_at(destination,
                                        transition->destination) != NULL)
            {
                return false;
            }
        }
    }

    return true;
}

bool world_init(WorldState *world)
{
    const MapDefinition *starting_map;

    if (world == NULL || !world_validate_catalog())
    {
        return false;
    }

    starting_map = world_get_map(MAP_RESIDENTIAL_DISTRICT);
    if (starting_map == NULL)
    {
        return false;
    }

    *world = (WorldState){
        .current_map = starting_map->id,
        .position = starting_map->spawn};
    return true;
}

static bool world_state_is_valid(const WorldState *world,
                                 const MapDefinition **current_map,
                                 WorldActionFailure *failure)
{
    const MapDefinition *map;
    TileType current_tile;

    if (failure == NULL)
    {
        return false;
    }
    *failure = WORLD_FAILURE_INVALID_MAP;

    if (world == NULL || current_map == NULL ||
        !map_id_is_valid(world->current_map))
    {
        return false;
    }

    map = world_get_map(world->current_map);
    if (map == NULL)
    {
        return false;
    }
    if (!world_get_tile(map, world->position, &current_tile) ||
        !world_tile_is_passable(current_tile))
    {
        *failure = WORLD_FAILURE_INVALID_POSITION;
        return false;
    }

    for (size_t i = 0; i < WORLD_EVENT_COUNT; ++i)
    {
        if (world->triggered_events[i] &&
            (i == WORLD_EVENT_NONE ||
             world_get_event_by_id((WorldEventId)i) == NULL))
        {
            *failure = WORLD_FAILURE_INVALID_EVENT;
            return false;
        }
    }

    for (size_t i = 0; i < WORLD_OBJECT_COUNT; ++i)
    {
        if (world->discovered_objects[i] &&
            (i == WORLD_OBJECT_NONE ||
             world_get_object_by_id((WorldObjectId)i) == NULL))
        {
            *failure = WORLD_FAILURE_INVALID_OBJECT;
            return false;
        }
        if (world->interacted_objects[i] &&
            (i == WORLD_OBJECT_NONE ||
             !world->discovered_objects[i] ||
             world_get_object_by_id((WorldObjectId)i) == NULL))
        {
            *failure = WORLD_FAILURE_INVALID_OBJECT;
            return false;
        }
    }

    *current_map = map;
    *failure = WORLD_FAILURE_NONE;
    return true;
}

bool world_state_validate(const WorldState *world)
{
    const MapDefinition *current_map;
    WorldActionFailure failure;

    return world_state_is_valid(world, &current_map, &failure);
}

static bool direction_is_valid(Direction direction)
{
    switch (direction)
    {
    case DIRECTION_NORTH:
    case DIRECTION_EAST:
    case DIRECTION_SOUTH:
    case DIRECTION_WEST:
        return true;
    default:
        return false;
    }
}

static bool move_target(Position current, Direction direction, Position *target)
{
    *target = current;

    switch (direction)
    {
    case DIRECTION_NORTH:
        if (target->y <= 0)
        {
            return false;
        }
        --target->y;
        return true;
    case DIRECTION_EAST:
        if (target->x == INT_MAX)
        {
            return false;
        }
        ++target->x;
        return true;
    case DIRECTION_SOUTH:
        if (target->y == INT_MAX)
        {
            return false;
        }
        ++target->y;
        return true;
    case DIRECTION_WEST:
        if (target->x <= 0)
        {
            return false;
        }
        --target->x;
        return true;
    default:
        return false;
    }
}

static bool process_arrival(WorldState *world, const MapDefinition *map,
                            Position position, WorldActionResult *result,
                            WorldActionFailure *failure)
{
    const MapEventDefinition *event;
    const MapObjectDefinition *object;

    *failure = WORLD_FAILURE_NONE;
    event = world_get_event_at(map, position);
    if (event != NULL)
    {
        if (!event_id_is_valid(event->id) ||
            world_get_event_by_id(event->id) != event)
        {
            *failure = WORLD_FAILURE_INVALID_EVENT;
            return false;
        }

        bool already_reported = false;

        for (size_t i = 0; i < result->event_count; ++i)
        {
            if (result->event_ids[i] == event->id)
            {
                already_reported = true;
                break;
            }
        }

        if (!already_reported &&
            (event->policy == WORLD_EVENT_REPEATABLE ||
             !world->triggered_events[event->id]))
        {
            if (event->policy == WORLD_EVENT_ONE_TIME)
            {
                world->triggered_events[event->id] = true;
            }
            if (result->event_count >= WORLD_ACTION_MAX_TOUCHED_TILES)
            {
                *failure = WORLD_FAILURE_INVALID_EVENT;
                return false;
            }
            result->event_ids[result->event_count++] = event->id;
        }
    }

    object = world_get_object_at(map, position);
    if (object != NULL)
    {
        if (!object_id_is_valid(object->id) ||
            world_get_object_by_id(object->id) != object)
        {
            *failure = WORLD_FAILURE_INVALID_OBJECT;
            return false;
        }

        if (!world->discovered_objects[object->id])
        {
            if (result->discovered_object_count >=
                WORLD_ACTION_MAX_TOUCHED_TILES)
            {
                *failure = WORLD_FAILURE_INVALID_OBJECT;
                return false;
            }
            world->discovered_objects[object->id] = true;
            result->discovered_object_ids[result->discovered_object_count++] = object->id;
        }
    }

    return true;
}

static WorldActionResult world_move_impl(
    WorldState *world, Direction direction,
    const MapTransitionDefinition *transition_override)
{
    const MapDefinition *source_map;
    const MapDefinition *destination_map;
    const MapTransitionDefinition *transition;
    WorldState next_state;
    Position target;
    Position arrival_position;
    TileType target_tile;
    WorldActionFailure failure;
    WorldActionResult result;

    if (!world_state_is_valid(world, &source_map, &failure))
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 failure);
    }

    if (!direction_is_valid(direction))
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 WORLD_FAILURE_INVALID_DIRECTION);
    }

    if (!move_target(world->position, direction, &target) ||
        !position_is_in_bounds(source_map, target))
    {
        return make_world_result(WORLD_ACTION_BLOCKED,
                                 WORLD_FAILURE_BOUNDARY);
    }

    if (!world_get_tile(source_map, target, &target_tile))
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 WORLD_FAILURE_INVALID_MAP);
    }

    if (!world_tile_is_passable(target_tile))
    {
        return make_world_result(WORLD_ACTION_BLOCKED,
                                 WORLD_FAILURE_IMPASSABLE_TERRAIN);
    }

    transition = transition_override == NULL
                     ? world_get_transition_at(source_map, target)
                     : (same_position(transition_override->source, target)
                            ? transition_override
                            : NULL);
    destination_map = NULL;
    arrival_position = target;
    if (transition != NULL)
    {
        destination_map = world_get_map(transition->destination_map);
        if (destination_map == NULL ||
            !map_position_is_passable(destination_map,
                                      transition->destination) ||
            world_get_transition_at(destination_map,
                                    transition->destination) != NULL)
        {
            return make_world_result(WORLD_ACTION_BLOCKED,
                                     WORLD_FAILURE_INVALID_TRANSITION);
        }
        arrival_position = transition->destination;
    }

    result = make_world_result(
        transition == NULL ? WORLD_ACTION_MOVED : WORLD_ACTION_TRANSITIONED,
        WORLD_FAILURE_NONE);
    next_state = *world;
    if (!process_arrival(&next_state, source_map, target, &result, &failure))
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 failure);
    }

    if (transition == NULL)
    {
        next_state.position = target;
    }
    else
    {
        next_state.current_map = destination_map->id;
        next_state.position = transition->destination;
        result.destination_map = destination_map->id;
        result.destination_zone = destination_map->zone;
    }

    if (transition != NULL &&
        !process_arrival(&next_state, destination_map, arrival_position,
                         &result, &failure))
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 failure);
    }

    *world = next_state;
    return result;
}

WorldActionResult world_move(WorldState *world, Direction direction)
{
    return world_move_impl(world, direction, NULL);
}

#ifdef WORLD_TESTING
WorldActionResult world_test_move_with_transition(
    WorldState *world, Direction direction,
    const MapTransitionDefinition *transition)
{
    return world_move_impl(world, direction, transition);
}
#endif

WorldActionResult world_interact(WorldState *world)
{
    const MapDefinition *map;
    const MapObjectDefinition *object;
    WorldActionFailure failure;
    WorldActionResult result;

    if (!world_state_is_valid(world, &map, &failure))
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 failure);
    }

    object = world_get_object_at(map, world->position);
    if (object == NULL)
    {
        return make_world_result(WORLD_ACTION_NO_OBJECT,
                                 WORLD_FAILURE_NONE);
    }
    if (!object_id_is_valid(object->id) ||
        world_get_object_by_id(object->id) != object)
    {
        return make_world_result(WORLD_ACTION_INVALID_STATE,
                                 WORLD_FAILURE_INVALID_OBJECT);
    }

    result = make_world_result(WORLD_ACTION_INTERACTED, WORLD_FAILURE_NONE);
    result.object_id = object->id;
    if (!world->discovered_objects[object->id])
    {
        world->discovered_objects[object->id] = true;
    }
    if (world->interacted_objects[object->id] && !object->repeatable)
    {
        result.status = WORLD_ACTION_ALREADY_USED;
        return result;
    }

    world->interacted_objects[object->id] = true;
    return result;
}

#undef INITIAL_MAP_WIDTH
#undef INITIAL_MAP_HEIGHT
#undef ARRAY_COUNT
