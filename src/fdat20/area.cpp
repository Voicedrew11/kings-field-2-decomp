#include <kf/game/actor.h>
#include <kf/game/event_stream.h>
#include <kf/game/event_state.h>
#include <kf/game/graphics.h>
#include <kf/game/map_object.h>
#include <kf/game/audio.h>
#include <kf/game/effect.h>
#include <kf/game/magic.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>
#include <psyq/libc.h>
#include <psyq/sdk.h>

MATRIX spin_light_rotation = {{{3000, 1000, -1500}, {-2000, 1000, -3400}, {-1300, -1000, 1024}},
                              {0, 0, 0}};

CollisionDefaultRow gate_lighting_dark = {
    {{{3800, -2800, 1024}, {-3000, -3600, -3400}, {-1300, 2700, 1024}}, 0},
    {{1288, 1288, 1288, 1288, 1288, 1288, 1288, 1288, 1288}},
    {{{30, 30, 30}, 0}, 12000},
};

CollisionDefaultRow gate_lighting_lit = {
    {{{3800, -2800, 1024}, {-3000, -3600, -3400}, {-1300, 2700, 1024}}, 0},
    {{2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048}},
    {{{30, 30, 30}, 0}, 19000},
};

CollisionDefaultRow spin_light_rest = {
    {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, 0},
    {{4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095}},
    {{{160, 160, 160}, 0}, 14000},
};

s16 spin_speed = 128;

s16 gate_light_progress = 0;

static u16 spin_angle;

void func_8019f2b8(void)
{
}

void func_8019f2c0(CollisionDefaultRow *start, CollisionDefaultRow *end,
                   CollisionDefaultRow *output, s32 fraction)
{
    fixed_lerp_nine_halfwords_q12(start->motion.values, end->motion.values,
                                  output->motion.values, fraction);
    fixed_lerp_nine_halfwords_q12(start->rotation.m[0], end->rotation.m[0],
                                  output->rotation.m[0], fraction);
    output->filter.kinds.types[0] = fixed_lerp_q12(start->filter.kinds.types[0],
                                                   end->filter.kinds.types[0], fraction);
    output->filter.kinds.types[1] = fixed_lerp_q12(start->filter.kinds.types[1],
                                                   end->filter.kinds.types[1], fraction);
    output->filter.kinds.types[2] = fixed_lerp_q12(start->filter.kinds.types[2],
                                                   end->filter.kinds.types[2], fraction);

    output->filter.angle = fixed_lerp_q12((s16)start->filter.angle,
                                          (s16)end->filter.angle, fraction);
}

void func_8019f378(void)
{
    s32 lamp;
    MapPlacedEntry *entry;

    func_8019f2c0(&gate_lighting_dark, &gate_lighting_lit, &collision_default_rows[62],
                  gate_light_progress & 0x1e00);
    reset_collision_rows_and_overlay();
    scene_display_sys.collision_rotation_dirty = TRUE;
    lamp = 0;
    entry = &scene_display_sys.map_placed_entries[9];
    do {
        if (lamp < gate_light_progress / 512) {
            entry->layer_mask = MAP_LAYER_BOTH;
        } else {
            entry->layer_mask = MAP_LAYER_NONE;
        }
        lamp++;
        entry++;
    } while (lamp < 8);
}

void func_8019f424(void)
{
    if (cur_evt_state.control.bytes[24] == 0) {
        map_objects_slots.objects[287].layer_mask = MAP_LAYER_NONE;
    }
    map_objects_slots.objects[280].tail.params.fields.event_mask = 0xff;
    if (cur_evt_state.control.bytes[23] != 5) {
        map_objects_slots.objects[281].tail.params.fields.event_mask = 190;
        map_objects_slots.objects[282].tail.params.fields.event_mask = 190;
        map_objects_slots.objects[283].tail.params.fields.event_mask = 190;
        map_objects_slots.objects[284].tail.params.fields.event_mask = 190;
        map_objects_slots.objects[285].tail.params.fields.event_mask = 190;
        map_objects_slots.objects[286].tail.params.fields.event_mask = 190;
        actor_status.actors[180].lifecycle = ACTOR_LIFECYCLE_DORMANT;
        actor_status.actors[181].lifecycle = ACTOR_LIFECYCLE_DORMANT;
        actor_status.actors[182].lifecycle = ACTOR_LIFECYCLE_DORMANT;
        actor_status.actors[183].lifecycle = ACTOR_LIFECYCLE_DORMANT;
        actor_status.actors[184].lifecycle = ACTOR_LIFECYCLE_DORMANT;
        cur_evt_state.control.bytes[23] = 0;
    } else {
        map_objects_slots.objects[281].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[282].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[283].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[284].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[285].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[286].tail.params.fields.event_mask = 0xff;
    }
    if (cur_evt_state.control.bytes[31] == 0) {
        gate_light_progress = 0;
    } else {
        gate_light_progress = 4096;
    }
    func_8019f378();
}

void func_8019f53c(void)
{
    MATRIX rotation;

    if (cur_evt_state.control.bytes[23] == 5 && cur_evt_state.control.bytes[24] == 1
        && map_objects_slots.objects[288].position.vy < -16092) {
        map_objects_slots.objects[288].position.vy += 128;
    }
    if (cur_evt_state.control.bytes[31] != 0 && gate_light_progress < 4096) {
        gate_light_progress += 64;
        func_8019f378();
    }
    if (map_objects_slots.objects[192].object_id == OBJECT_NONE) {
        if (spin_speed == 0) {
            return;
        }
        spin_speed--;
    }
    if (spin_speed != 0) {
        spin_angle += spin_speed;
        matrix_set_rotation_y(spin_angle, &rotation);
        MulMatrix0(&spin_light_rotation, &rotation, (MATRIX *)&scene_display_sys.collision_rows[63]);
    }
}

void func_8019f660(void)
{
    event_target_stream_execute(&actor_status.actors[180]);
    cur_evt_state.control.fields.script_control_after_fall[0] = 1;
}

void func_8019f694(MapObject *object)
{
    switch (object->tail.params.fields.linked_object.bytes.high) {
    case 0:
        switch (cur_evt_state.control.bytes[23]) {
        case 0:
            if (map_objects_slots.objects[280].action_timer == 21) {
                map_objects_slots.objects[280].tail.params.fields.event_mask = 190;
                map_objects_slots.objects[281].tail.params.fields.event_mask = 191;
            }
            break;
        case 1:
            map_objects_slots.objects[281].tail.params.fields.event_mask = 0xff;
            map_objects_slots.objects[282].tail.params.fields.event_mask = 191;
            break;
        case 2:
            map_objects_slots.objects[282].tail.params.fields.event_mask = 0xff;
            map_objects_slots.objects[283].tail.params.fields.event_mask = 191;
            break;
        case 3:
            map_objects_slots.objects[283].tail.params.fields.event_mask = 0xff;
            map_objects_slots.objects[284].tail.params.fields.event_mask = 191;
            break;
        case 4:
            map_objects_slots.objects[284].tail.params.fields.event_mask = 0xff;
            map_objects_slots.objects[285].tail.params.fields.event_mask = 191;
            break;
        }
        break;
    case 1:
        if (cur_evt_state.control.bytes[23] == 0) {
            map_objects_slots.objects[281].tail.params.fields.event_mask = 190;
        }
        break;
    case 2:
        if (cur_evt_state.control.bytes[23] == 1) {
            map_objects_slots.objects[282].tail.params.fields.event_mask = 190;
        }
        break;
    case 3:
        if (cur_evt_state.control.bytes[23] == 2) {
            map_objects_slots.objects[283].tail.params.fields.event_mask = 190;
        }
        break;
    case 4:
        if (cur_evt_state.control.bytes[23] == 3) {
            map_objects_slots.objects[284].tail.params.fields.event_mask = 190;
        }
        break;
    case 5:
        if (cur_evt_state.control.bytes[23] == 4) {
            map_objects_slots.objects[285].tail.params.fields.event_mask = 190;
            cur_evt_state.control.bytes[31] = 1;
        }
        break;
    case 6:
        if (cur_evt_state.control.bytes[85] == 0) {
            if (cur_evt_state.control.bytes[29] == 0) {
                func_8019f660();
            }
            if (actor_status.actors[180].action_state.signed_state == 0) {
                actor_status.actors[180].action_state.signed_state = 1;
            }
            player_clear_motion();
        }
        break;
    case 7:
        map_objects_slots.objects[286].tail.params.fields.event_mask = 0xff;
        break;
    case 8:
        func_8019f424();
        break;
    case 99:
        if (rand() < 300) {
            player_apply_damage(0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, NULL);
        }
        break;
    }
}

void func_8019f944(Actor *actor, s32 amount)
{
    if (actor - actor_status.actors == 180
        && cur_evt_state.control.fields.script_control_after_fall[0] == 0) {
        actor->health += amount;
        func_8019f660();
    }
}

void func_8019f9c8(Actor *actor)
{
    switch (actor->group_index) {
    case 12:
        map_objects_slots.objects[281].tail.params.fields.event_mask = 191;
        cur_evt_state.control.bytes[23] = 1;
        break;
    case 13:
        map_objects_slots.objects[282].tail.params.fields.event_mask = 191;
        cur_evt_state.control.bytes[23] = 2;
        break;
    case 11:
        map_objects_slots.objects[283].tail.params.fields.event_mask = 191;
        cur_evt_state.control.bytes[23] = 3;
        break;
    case 10:
        map_objects_slots.objects[284].tail.params.fields.event_mask = 191;
        cur_evt_state.control.bytes[23] = 4;
        break;
    case 14:
        map_objects_slots.objects[280].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[285].tail.params.fields.event_mask = 0xff;
        map_objects_slots.objects[286].tail.params.fields.event_mask = 191;
        cur_evt_state.control.bytes[23] = 5;
        cur_evt_state.control.bytes[85] = 1;
        break;
    }
}

void func_8019fac0(Actor *actor, s32 mode)
{
    if (mode == 0) {
        TargetGroup *group = &actor_status.target_groups[actor->group_index];

        *(u8 *)group->targets[0].pointer = 240;
        actor_select_target_type_in_own_group(actor, ACTOR_TARGET_DEATH);
    }
}

void func_8019fb10(MapObject *object, const u8 *flag)
{
    if (*flag == 165) {
        object->action = MAP_OBJECT_OP_EFFECT_EMITTER;
        object->lighting_override_index = enum_decode<LightingIndex>(63);
        object->lighting_blend_q12 = 4096;
    }
}

void func_8019fb3c(void)
{
    MapObject *object;
    SVECTOR direction;
    struct VecXZi forward;
    VECTOR position;

    if (map_objects_slots.objects[192].object_id == OBJECT_NONE) {
        return;
    }
    object = map_objects_slots.current_collision_object;
    if (object->action != MAP_OBJECT_OP_EFFECT_EMITTER) {
        return;
    }
    if ((object->collision_flags & MAP_OBJECT_FLAG_RENDERED) == MAP_OBJECT_FLAGS_NONE) {
        return;
    }
    angle_to_forward_xz(rand(), &forward);
    direction.vz = 0;
    direction.vx = 0;
    direction.vy = -200;
    position.vx = (forward.x * 800 >> 12) + object->position.vx;
    position.vz = (forward.z * 800 >> 12) + object->position.vz;
    position.vy = object->position.vy - 300;
    effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &position, &direction, 1024, 0, 20, 14, -5);
    if (rand() < 0x2000) {
        audio_play_spatial_range(245, &object->position, 110, 0x3800, 0x5000, (rand() >> 12) - 4);
    }
}

void func_8019fca0(void)
{
    func_8019f424();
    cur_evt_state.control.bytes[70] = 1;
    collision_default_rows[63] = spin_light_rest;
    reset_collision_rows_and_overlay();
    scene_display_sys.collision_rotation_dirty = TRUE;
    refresh_collision_row_rotations();
}
