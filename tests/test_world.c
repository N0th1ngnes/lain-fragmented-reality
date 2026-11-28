#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "world.h"

WorldActionResult world_test_move_with_transition(
    WorldState *world, Direction direction,
    const MapTransitionDefinition *transition);

static void test_catalog(void)
{
    for (int id = 0; id < MAP_COUNT; ++id) {
        const MapDefinition *map = world_get_map((MapId)id);

        assert(map != NULL);
        assert(map->id == (MapId)id);
        assert(map->width >= 10);
        assert(map->height >= 10);
        assert(map->zone >= 0 && map->zone < ZONE_COUNT);
        assert(world_zone_name(map->zone) != NULL);
        if (!world_validate_map(map)) {
            fprintf(stderr,
                    "Map validation failed: id=%d, dimensions=%zux%zu, "
                    "tile_count=%zu, spawn=(%d,%d)\n",
                    id, map->width, map->height, map->tile_count,
                    map->spawn.x, map->spawn.y);
            abort();
        }
    }

    assert(world_get_map(MAP_INVALID) == NULL);
    assert(world_get_map((MapId)MAP_COUNT) == NULL);
    assert(world_zone_name(ZONE_INVALID) == NULL);
    assert(world_validate_catalog());
}

static void test_tile_queries(void)
{
    const MapDefinition *map = world_get_map(MAP_RESIDENTIAL_DISTRICT);
    TileType tile;

    assert(world_get_tile(map, (Position){0, 0}, &tile));
    assert(tile == TILE_WALL);
    assert(!world_tile_is_passable(tile));

    assert(world_get_tile(map, (Position){2, 2}, &tile));
    assert(world_tile_is_passable(tile));

    assert(!world_get_tile(map, (Position){-1, 0}, &tile));
    assert(!world_get_tile(map, (Position){0, -1}, &tile));
    assert(!world_get_tile(map, (Position){(int)map->width, 0}, &tile));
    assert(!world_get_tile(map, (Position){0, (int)map->height}, &tile));
    assert(!world_get_tile(NULL, (Position){0, 0}, &tile));
    assert(!world_get_tile(map, (Position){0, 0}, NULL));
}

static void test_feature_queries(void)
{
    const MapDefinition *residential =
        world_get_map(MAP_RESIDENTIAL_DISTRICT);

    assert(residential != NULL);
    assert(world_get_object_at(residential, (Position){4, 4}) != NULL);
    assert(world_get_event_at(residential, (Position){4, 4}) != NULL);
    assert(world_get_transition_at(residential, (Position){11, 5}) != NULL);
    assert(world_get_object_by_id(WORLD_OBJECT_RESIDENTIAL_TERMINAL) != NULL);
    assert(world_get_event_by_id(WORLD_EVENT_RESIDENTIAL_TRACE) != NULL);
    assert(world_get_object_by_id(WORLD_OBJECT_NONE) == NULL);
    assert(world_get_event_by_id(WORLD_EVENT_NONE) == NULL);
    assert(world_get_object_at(residential, (Position){-1, 0}) == NULL);
    assert(world_get_event_at(residential, (Position){12, 0}) == NULL);
    assert(world_get_transition_at(NULL, (Position){0, 0}) == NULL);
}

static void test_invalid_map_definitions(void)
{
    static const TileType terrain[4] = {
        TILE_FLOOR, TILE_FLOOR, TILE_FLOOR, TILE_FLOOR
    };
    static const TileType single_tile[1] = {TILE_FLOOR};
    MapDefinition map = {
        MAP_RESIDENTIAL_DISTRICT,
        ZONE_RESIDENTIAL_DISTRICT,
        2,
        2,
        4,
        terrain,
        {0, 0},
        NULL,
        0,
        NULL,
        0,
        NULL,
        0
    };

    assert(world_validate_map(&map));

    map.tile_count = 3;
    assert(!world_validate_map(&map));

    map.width = (size_t)-1;
    map.height = 2;
    map.tile_count = 1;
    map.terrain = single_tile;
    assert(!world_validate_map(&map));

    map.width = 2;
    map.height = 2;
    map.tile_count = 4;
    map.terrain = terrain;
    map.spawn = (Position){2, 0};
    assert(!world_validate_map(&map));

    map.spawn = (Position){0, 0};
    map.id = (MapId)MAP_COUNT;
    assert(!world_validate_map(&map));
}

static void test_invalid_feature_definitions(void)
{
    static const TileType terrain[4] = {
        TILE_FLOOR, TILE_FLOOR, TILE_FLOOR, TILE_FLOOR
    };
    static const MapEventDefinition invalid_event[] = {
        {{1, 1}, (WorldEventId)WORLD_EVENT_COUNT, WORLD_EVENT_ONE_TIME, "Invalid"}
    };
    static const MapEventDefinition duplicate_events[] = {
        {{0, 1}, WORLD_EVENT_RESIDENTIAL_TRACE, WORLD_EVENT_ONE_TIME, "First"},
        {{1, 0}, WORLD_EVENT_RESIDENTIAL_TRACE, WORLD_EVENT_REPEATABLE, "Second"}
    };
    static const MapEventDefinition missing_message[] = {
        {{1, 1}, WORLD_EVENT_RESIDENTIAL_TRACE, WORLD_EVENT_ONE_TIME, NULL}
    };
    static const MapObjectDefinition invalid_object[] = {
        {{1, 1}, (WorldObjectId)WORLD_OBJECT_COUNT, false, "Invalid", "Invalid"}
    };
    static const MapTransitionDefinition invalid_transition[] = {
        {{0, 1}, (MapId)MAP_COUNT, {1, 1}}
    };
    MapDefinition map = {
        MAP_RESIDENTIAL_DISTRICT,
        ZONE_RESIDENTIAL_DISTRICT,
        2,
        2,
        4,
        terrain,
        {0, 0},
        NULL,
        0,
        invalid_event,
        1,
        NULL,
        0
    };

    assert(!world_validate_map(&map));

    map.events = missing_message;
    map.event_count = 1;
    assert(!world_validate_map(&map));

    map.events = duplicate_events;
    map.event_count = 2;
    assert(!world_validate_map(&map));

    map.events = NULL;
    map.event_count = 0;
    map.objects = invalid_object;
    map.object_count = 1;
    assert(!world_validate_map(&map));

    map.objects = NULL;
    map.object_count = 0;
    map.transitions = invalid_transition;
    map.transition_count = 1;
    assert(!world_validate_map(&map));
}

static void assert_world_state_equal(const WorldState *left,
                                    const WorldState *right)
{
    assert(left->current_map == right->current_map);
    assert(left->position.x == right->position.x);
    assert(left->position.y == right->position.y);

    for (size_t i = 0; i < WORLD_EVENT_COUNT; ++i) {
        assert(left->triggered_events[i] == right->triggered_events[i]);
    }
    for (size_t i = 0; i < WORLD_OBJECT_COUNT; ++i) {
        assert(left->discovered_objects[i] == right->discovered_objects[i]);
        assert(left->interacted_objects[i] == right->interacted_objects[i]);
    }
}

static void test_all_map_boundaries(void)
{
    static const struct {
        MapId map;
        Position position;
        Direction direction;
    } cases[] = {
        {MAP_ABANDONED_CITY, {0, 5}, DIRECTION_WEST},
        {MAP_RESIDENTIAL_DISTRICT, {11, 5}, DIRECTION_EAST},
        {MAP_DISTORTED_REALITY, {5, 0}, DIRECTION_NORTH},
        {MAP_WIRED, {5, 11}, DIRECTION_SOUTH}
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        WorldState world;
        WorldState before;
        WorldActionResult result;
        TileType tile;
        const MapDefinition *map;

        assert(world_init(&world));
        world.current_map = cases[i].map;
        world.position = cases[i].position;
        map = world_get_map(world.current_map);
        assert(map != NULL);
        assert(world_get_tile(map, world.position, &tile));
        assert(world_tile_is_passable(tile));

        before = world;
        result = world_move(&world, cases[i].direction);
        assert(result.status == WORLD_ACTION_BLOCKED);
        assert(result.failure == WORLD_FAILURE_BOUNDARY);
        assert_world_state_equal(&world, &before);
    }
}

static void assert_invalid_transition_is_atomic(MapId destination_map,
                                                Position destination)
{
    WorldState world;
    WorldState before;
    MapTransitionDefinition transition = {
        {11, 5},
        destination_map,
        destination
    };
    WorldActionResult result;

    assert(world_init(&world));
    world.position = (Position){10, 5};
    world.triggered_events[WORLD_EVENT_RESIDENTIAL_TRACE] = true;
    world.discovered_objects[WORLD_OBJECT_RESIDENTIAL_TERMINAL] = true;
    world.interacted_objects[WORLD_OBJECT_RESIDENTIAL_TERMINAL] = true;
    before = world;

    result = world_test_move_with_transition(
        &world, DIRECTION_EAST, &transition);
    assert(result.status == WORLD_ACTION_BLOCKED);
    assert(result.failure == WORLD_FAILURE_INVALID_TRANSITION);
    assert_world_state_equal(&world, &before);
}

static void test_invalid_transitions_are_atomic(void)
{
    assert_invalid_transition_is_atomic((MapId)MAP_COUNT, (Position){1, 5});
    assert_invalid_transition_is_atomic(MAP_ABANDONED_CITY,
                                        (Position){12, 5});
    assert_invalid_transition_is_atomic(MAP_ABANDONED_CITY,
                                        (Position){0, 0});
}

static void test_movement_and_events(void)
{
    WorldState world;
    WorldActionResult result;

    assert(!world_init(NULL));
    assert(world_init(&world));
    assert(world.current_map == MAP_RESIDENTIAL_DISTRICT);
    assert(world.position.x == 2 && world.position.y == 2);
    world.position = (Position){5, 5};

    result = world_move(&world, DIRECTION_NORTH);
    assert(result.status == WORLD_ACTION_MOVED);
    assert(world.position.x == 5 && world.position.y == 4);
    result = world_move(&world, DIRECTION_EAST);
    assert(result.status == WORLD_ACTION_MOVED);
    assert(world.position.x == 6 && world.position.y == 4);
    result = world_move(&world, DIRECTION_SOUTH);
    assert(result.status == WORLD_ACTION_MOVED);
    assert(world.position.x == 6 && world.position.y == 5);
    result = world_move(&world, DIRECTION_WEST);
    assert(result.status == WORLD_ACTION_MOVED);
    assert(world.position.x == 5 && world.position.y == 5);
    assert(result.object_id == WORLD_OBJECT_NONE);
    assert(result.destination_map == MAP_INVALID);
    assert(result.destination_zone == ZONE_INVALID);

    {
        WorldState before = world;

        result = world_move(&world, (Direction)-1);
        assert(result.status == WORLD_ACTION_INVALID_STATE);
        assert(result.failure == WORLD_FAILURE_INVALID_DIRECTION);
        assert(world.position.x == before.position.x);
        assert(world.position.y == before.position.y);
    }

    world.position = (Position){1, 1};
    result = world_move(&world, DIRECTION_WEST);
    assert(result.status == WORLD_ACTION_BLOCKED);
    assert(result.failure == WORLD_FAILURE_IMPASSABLE_TERRAIN);
    assert(world.position.x == 1 && world.position.y == 1);

    world.position = (Position){2, 0};
    result = world_move(&world, DIRECTION_SOUTH);
    assert(result.status == WORLD_ACTION_INVALID_STATE);
    assert(result.failure == WORLD_FAILURE_INVALID_POSITION);
    assert(world.position.x == 2 && world.position.y == 0);

    world.current_map = MAP_RESIDENTIAL_DISTRICT;
    world.position = (Position){10, 5};
    result = world_move(&world, DIRECTION_EAST);
    assert(result.status == WORLD_ACTION_TRANSITIONED);
    assert(result.destination_map == MAP_ABANDONED_CITY);
    assert(result.destination_zone == ZONE_ABANDONED_CITY);
    assert(world.current_map == MAP_ABANDONED_CITY);
    assert(world.position.x == 1 && world.position.y == 5);
    assert(result.event_count == 2);
    assert(result.event_ids[0] == WORLD_EVENT_RESIDENTIAL_GATE);
    assert(result.event_ids[1] == WORLD_EVENT_ABANDONED_ARRIVAL);
    assert(!world.triggered_events[WORLD_EVENT_RESIDENTIAL_GATE]);
    assert(world.triggered_events[WORLD_EVENT_ABANDONED_ARRIVAL]);

    result = world_move(&world, DIRECTION_WEST);
    assert(result.status == WORLD_ACTION_TRANSITIONED);
    assert(world.current_map == MAP_RESIDENTIAL_DISTRICT);
    assert(world.position.x == 10 && world.position.y == 5);
    result = world_move(&world, DIRECTION_EAST);
    assert(result.status == WORLD_ACTION_TRANSITIONED);
    assert(result.event_count == 1);
    assert(result.event_ids[0] == WORLD_EVENT_RESIDENTIAL_GATE);

    world.current_map = MAP_RESIDENTIAL_DISTRICT;
    world.position = (Position){3, 4};
    result = world_move(&world, DIRECTION_EAST);
    assert(result.status == WORLD_ACTION_MOVED);
    assert(result.event_count == 1);
    assert(result.event_ids[0] == WORLD_EVENT_RESIDENTIAL_TRACE);
    assert(result.discovered_object_count == 1);
    assert(result.discovered_object_ids[0] ==
           WORLD_OBJECT_RESIDENTIAL_TERMINAL);
    assert(world.triggered_events[WORLD_EVENT_RESIDENTIAL_TRACE]);
}

static void test_interactions_and_invalid_state(void)
{
    WorldState world;
    WorldState before;
    WorldActionResult result;

    assert(world_init(&world));
    assert(world_state_validate(&world));
    world.position = (Position){-1, 0};
    assert(!world_state_validate(&world));
    world.position = (Position){2, 2};
    assert(world_state_validate(&world));
    result = world_interact(&world);
    assert(result.status == WORLD_ACTION_NO_OBJECT);
    assert(result.object_id == WORLD_OBJECT_NONE);

    world.position = (Position){4, 4};
    result = world_interact(&world);
    assert(result.status == WORLD_ACTION_INTERACTED);
    assert(result.object_id == WORLD_OBJECT_RESIDENTIAL_TERMINAL);
    assert(world.discovered_objects[WORLD_OBJECT_RESIDENTIAL_TERMINAL]);
    assert(world.interacted_objects[WORLD_OBJECT_RESIDENTIAL_TERMINAL]);

    result = world_interact(&world);
    assert(result.status == WORLD_ACTION_INTERACTED);

    world.current_map = MAP_ABANDONED_CITY;
    world.position = (Position){3, 3};
    result = world_interact(&world);
    assert(result.status == WORLD_ACTION_INTERACTED);
    assert(result.object_id == WORLD_OBJECT_ABANDONED_TERMINAL);
    result = world_interact(&world);
    assert(result.status == WORLD_ACTION_ALREADY_USED);
    assert(result.object_id == WORLD_OBJECT_ABANDONED_TERMINAL);

    world.current_map = (MapId)MAP_COUNT;
    assert(!world_state_validate(&world));
    before = world;
    result = world_move(&world, DIRECTION_NORTH);
    assert(result.status == WORLD_ACTION_INVALID_STATE);
    assert(result.failure == WORLD_FAILURE_INVALID_MAP);
    assert(world.current_map == before.current_map);
    assert(world.position.x == before.position.x);
    assert(world.position.y == before.position.y);
}

int main(void)
{
    test_catalog();
    test_tile_queries();
    test_feature_queries();
    test_invalid_map_definitions();
    test_invalid_feature_definitions();
    test_all_map_boundaries();
    test_invalid_transitions_are_atomic();
    test_movement_and_events();
    test_interactions_and_invalid_state();

    puts("World tests passed.");
    return 0;
}
