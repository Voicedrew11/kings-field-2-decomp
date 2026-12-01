#include <kf/game/map_placed.h>
#include <psyq/pad.h>
#include <kf/lib/null.h>
#include <kf/game/animation.h>
#include <psyq/libc.h>
#include <psyq/sdk.h>
#include <kf/game/graphics.h>
#include <kf/game/player.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>
#include <kf/game/tmd_packets.h>
#include <kf/lib/math.h>
#include <kf/game/callback.h>
#include <kf/game/map_cell.h>
#include <kf/game/memory.h>
#include <kf/game/asset.h>
#include <kf/game/render_model.h>
#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <kf/game/menu.h>
#include <kf/game/notification_quad.h>
#include <kf/game/notify.h>

enum {
    PROJECTION_DISTANCE = 200,
    CLIP_DEPTH = 100,
    CLIP_FAR = 0x10000,
    INITIAL_FOG_NEAR_DISTANCE = 0x59d8,
    /* SetFogNear takes a 15-bit distance at half scale. */
    FOG_DISTANCE_MASK = 0x7fff
};

enum {
    /* Fog near distances carry this flag above the 15-bit distance. */
    FOG_NEAR_FLAG = 0x8000,
    /* GTE FLAG bit 12: IR0 (depth-cue factor) saturated. A projected vertex
     * is kept only when this is the sole flag set. */
    GTE_FLAG_IR0_SATURATED = 0x1000,
    POLY_GT4_WORDS = 0x0c,
    POLY_GT3_WORDS = 0x09
};

#define GRAPHICS scene_display_sys
#define DISPLAY scene_display_sys.display_state

NotificationQuad notification_quads[7] = {
    {
        SPRITE_HIDDEN, 0, 0, 127, 14, 96, 203, 127, 14, 0x7f24, 0x1b
    },
    {
        SPRITE_HIDDEN, 0, 0, 127, 14, 160, 203, 127, 14, 0x7f24, 0x1b
    },
    {
        SPRITE_HIDDEN, 240, 0, 7, 14, 143, 203, 7, 14, 0x7f64, 0x1d
    },
    {
        SPRITE_HIDDEN, 240, 0, 7, 14, 134, 203, 7, 14, 0x7f64, 0x1d
    },
    {
        SPRITE_HIDDEN, 240, 0, 7, 14, 125, 203, 7, 14, 0x7f64, 0x1d
    },
    {
        SPRITE_HIDDEN, 240, 0, 7, 14, 116, 203, 7, 14, 0x7f64, 0x1d
    },
    {
        SPRITE_END, 0, 0, 0, 0, 0, 0, 0, 0, 0
    }
};

RenderModelRow render_model_rows[RENDER_MODEL_ROW_COUNT] = {
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD_COMPASS, 0, 0, {
            85, 85, 85, 0
        }, {
            290, 32, 50, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 1, 0, {
            256, 256, 256, 0
        }, {
            28, 25, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 2, 0, {
            256, 256, 256, 0
        }, {
            28, 42, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 3, 0, {
            256, 256, 256, 0
        }, {
            52, 25, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 3, 0, {
            256, 256, 256, 0
        }, {
            64, 25, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 3, 0, {
            256, 256, 256, 0
        }, {
            76, 25, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 3, 0, {
            256, 256, 256, 0
        }, {
            52, 42, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 3, 0, {
            256, 256, 256, 0
        }, {
            64, 42, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 3, 0, {
            256, 256, 256, 0
        }, {
            76, 42, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 13, 0, {
            64, 8, 2, 0
        }, {
            16, 35, 24, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 14, 0, {
            64, 8, 2, 0
        }, {
            16, 52, 24, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 15, 0, {
            204, 8, 2, 0
        }, {
            16, 35, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD, 15, 0, {
            204, 8, 2, 0
        }, {
            16, 52, 32, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_VISIBLE, 0, LIGHTING_HUD_GAUGE_BRIGHT, 16, 0, {
            178, 200, 2, 0
        }, {
            5, 12, 40, 0
        }, {
            0
        }, NULL
    },
    {
        SPRITE_END
    }
};

static RECT render_palette_rects[2] = { {
                                            0, 500, 16, 1
                                        }, {
                                            0, 499, 16, 1
                                        } };

/* Startup may replace this load-image table from the archive. */
CollisionDefaultRow collision_default_rows[COLLISION_ROW_COUNT] = {
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    { { { {
              0, 0, -4096
          }, {
              0, 0, -3800
          }, {
              0, 0, -3800
          } }, 0 }, { {
                          900, 900, 900, 900, 900, 900, 900, 900, 900
                      } }, { { {
                                   60, 60, 60
                               }, 0 }, 32000 } },
    { { { {
              0, 0, -4096
          }, {
              0, 0, -3800
          }, {
              0, 0, -3800
          } }, 0 }, { {
                          500, 500, 500, 500, 500, 500, 500, 500, 500
                      } }, { { {
                                   60, 60, 60
                               }, 0 }, 32000 } },
    { { { {
              0, 0, 0
          }, {
              0, 0, 0
          }, {
              0, 0, 0
          } }, 0 }, { {
                          0, 0, 0, 0, 0, 0, 0, 0, 0
                      } }, { { {
                                   60, 60, 60
                               }, 0 }, 0 } },
    { { { {
              0, 0, -4096
          }, {
              0, 0, -3800
          }, {
              0, 0, -3800
          } }, 0 }, { {
                          900, 900, 900, 900, 900, 900, 900, 900, 900
                      } }, { { {
                                   90, 90, 90
                               }, 0 }, 32000 } },
    { { { {
              3800, -2800, 1024
          }, {
              -3000, -3600, -3400
          }, {
              -1300, 2700, 1024
          } }, 0 }, { {
                          1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024, 1024
                      } }, { { {
                                   90, 90, 90
                               }, 0 }, 32000 } },
    { { { {
              0, 3800, 0
          }, {
              -500, 3600, 0
          }, {
              0, 3700, 500
          } }, 0 }, { {
                          1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200, 1200
                      } }, { { {
                                   10, 10, 10
                               }, 0 }, 32000 } },
    { { { {
              0, 0, -4096
          }, {
              0, 0, -3800
          }, {
              0, 0, -3800
          } }, 0 }, { {
                          800, 800, 800, 600, 600, 600, 500, 500, 500
                      } }, { { {
                                   30, 25, 20
                               }, 0 }, 64268 } },
    { { { {
              3000, 3700, -1500
          }, {
              -2000, 3700, -3000
          }, {
              -1300, -1000, 1024
          } }, 0 }, { {
                          4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095, 4095
                      } }, { { {
                                   100, 100, 100
                               }, 0 }, 65535 } },
    { { { {
              0, 0, -4096
          }, {
              0, 0, -3800
          }, {
              0, 0, -3800
          } }, 0 }, { {
                          3095, 3095, 3095, 3095, 3095, 3095, 3095, 3095, 3095
                      } }, { { {
                                   60, 60, 60
                               }, 0 }, 32000 } },
    { { { {
              3800, -2800, 1024
          }, {
              -3000, -3600, -3400
          }, {
              -1300, 2700, 1024
          } }, 0 }, { {
                          3072, 3072, 3072, 3072, 3072, 3072, 3072, 3072, 3072
                      } }, { { {
                                   100, 100, 100
                               }, 0 }, 32000 } },
    { { { {
              0, 3800, 0
          }, {
              0, -3600, 0
          }, {
              0, 3700, 0
          } }, 0 }, { {
                          3000, 3000, 3000, 3000, 3000, 3000, 3000, 3000, 3000
                      } }, { { {
                                   0, 0, 0
                               }, 0 }, 32000 } },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    },
    {
        0
    }
};

MapMaskShapePair map_mask_pitch_shape_pairs[7] = {
    {
        0x0500, 0x0000
    },
    {
        (s16)0xf720, (s16)0xfb20
    },
    {
        0x0920, 0x0520
    },
    {
        0x0a80, 0x0480
    },
    {
        (s16)0xff20, (s16)0xfb20
    },
    {
        0x0120, 0x0520
    },
    {
        (s16)0xff80, (s16)0xfb80
    }
};

CVECTOR map_textured_primitive_color = {
    128, 128, 128, 0
};

s32 render_model_yaw_smoothing_accumulator = 0;

static s32 display_unreferenced_sdata_word = 0;

RECT menu_transition_rect = {
    DISPLAY_WIDTH, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT
};

u8 ot_packet_memory[DISPLAY_BUFFER_COUNT * GAME_PRIMITIVE_BUFFER_BYTES];

GraphicsRuntimeGame scene_display_sys;

s32 frame_cleared_state;

enum {
    TMD_DEPTH_SHIFT = 2
};

void fog_set_near(s32 distance)
{
    GRAPHICS.render_grid.fog_near_distance = distance;
    SetFogNear((distance & FOG_DISTANCE_MASK) >> 1, PROJECTION_DISTANCE);
}

void display_initialize(void)
{
    ResetGraph(GPU_RESET_KEEP_DISPLAY);
    SetDispMask(1);
    InitGeom();
    SetGeomOffset(DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2);
    SetGeomScreen(PROJECTION_DISTANCE);
    InitClip(GRAPHICS.clip_edges, DISPLAY_WIDTH, DISPLAY_HEIGHT, CLIP_DEPTH, 0, CLIP_FAR);
    SetDefDrawEnv(&GRAPHICS.display_draw_environments[0], 0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    SetDefDispEnv(&GRAPHICS.display_disp_environments[0], 0, DISPLAY_HEIGHT, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    SetDefDrawEnv(&GRAPHICS.display_draw_environments[1], 0, DISPLAY_HEIGHT, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    SetDefDispEnv(&GRAPHICS.display_disp_environments[1], 0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    GRAPHICS.display_draw_environments[0].dtd = GRAPHICS.display_draw_environments[1].dtd = 1;
    GRAPHICS.display_draw_environments[0].isbg = 1;
    GRAPHICS.display_draw_environments[1].isbg = 1;
    setRGB0(&GRAPHICS.display_draw_environments[0], 0, 0, 0);
    setRGB0(&GRAPHICS.display_draw_environments[1], 0, 0, 0);
    PutDispEnv(&GRAPHICS.display_disp_environments[0]);
    SetGeomScreen(PROJECTION_DISTANCE);
    SetBackColor(0, 0, 0);
    SetFarColor(0, 0, 0);
    fog_set_near(INITIAL_FOG_NEAR_DISTANCE);
    display_reset();
}

void display_reset(void)
{
    u8 *memory;
    NotificationId *message_id;
    u8 messages_left;
    FloorItem *item;
    s32 items_left;

    DISPLAY.buffer_index = DISPLAY_BUFFER_UNINITIALIZED;
    memory = ot_packet_memory;
    DISPLAY.primitive_buffers[0].start = DISPLAY.asset_load_buffer = memory;
    memory += GAME_PRIMITIVE_BUFFER_BYTES;
    DISPLAY.primitive_buffers[1].start = DISPLAY.primitive_buffers[0].end = memory;
    memory += GAME_PRIMITIVE_BUFFER_BYTES;
    DISPLAY.primitive_buffers[1].end = memory;
    GRAPHICS.notification_control.effect_phase = NOTIFICATION_IDLE;
    GRAPHICS.notification_control.queue_tail = 0;
    GRAPHICS.notification_control.queue_head = 0;
    message_id = GRAPHICS.notification_message_ids;
    messages_left = NOTIFICATION_CAPACITY - 1;
    do {
        *message_id++ = NOTIFICATION_NONE;
    } while (messages_left-- != 0);
    item = GRAPHICS.floor_items;
    for (items_left = FLOOR_ITEM_CAPACITY - 1; items_left != -1; items_left--) {
        item->kind = FLOOR_ITEM_NONE;
        item++;
    }
    GRAPHICS.color_overlay_control = COLOR_OVERLAY_OFF;
    GRAPHICS.map_placed_frame_counter = 0;
    pool_reset();
}

void display_begin_frame(void)
{
    DISPLAY.buffer_index = display_next_buffer(DISPLAY.buffer_index);
    DISPLAY.primitive_buffer = &DISPLAY.primitive_buffers[KF_ENUM_ENCODE(u8, DISPLAY.buffer_index)];
    DISPLAY.ordering_table = DISPLAY.ordering_tables[KF_ENUM_ENCODE(u8, DISPLAY.buffer_index)].entries;
    ClearOTagR(DISPLAY.ordering_table, GAME_ORDERING_TABLE_LENGTH);
    DISPLAY.primitive_buffer->cursor = DISPLAY.primitive_buffer->start;
    frame_cleared_state = 0;
    GRAPHICS.frame_counter_b = 0;
    GRAPHICS.frame_counter_a = 0;
}

void display_present_frame(void)
{
    DrawSync(0);
    VSync(0);
    PutDrawEnv(&GRAPHICS.display_draw_environments[KF_ENUM_ENCODE(u8, DISPLAY.buffer_index)]);
    PutDispEnv(&GRAPHICS.display_disp_environments[KF_ENUM_ENCODE(u8, DISPLAY.buffer_index)]);
    DrawOTag(DISPLAY.ordering_table + (GAME_ORDERING_TABLE_LENGTH - 1));
}

void tmd_select(u16 slot)
{
    GRAPHICS.tmd_state.current_asset = GRAPHICS.tmd_state.slots[slot];
}

TmdObject *tmd_get_object(u16 index)
{
    return TMD_OBJECTS(GRAPHICS.tmd_state.current_asset) + index;
}

void tmd_set_current_vertices(SVECTOR *vertices)
{
    GRAPHICS.current_tmd_vertices = vertices;
}

void tmd_select_object_vertices(u16 index)
{
    GRAPHICS.current_tmd_vertices =
        TMD_OBJECT_VERTICES(GRAPHICS.tmd_state.current_asset, tmd_get_object(index));
}

void display_set_view_transform(const VECTOR *position, const SVECTOR *rotation)
{
    struct EulerAngles angles;

    if (position != NULL) {
        GRAPHICS.render_state.view_position = *position;
        GRAPHICS.render_state.view_cell_x =
            GRAPHICS.render_state.view_position.vx >> FIXED11_BITS;
        GRAPHICS.render_state.view_cell_z =
            GRAPHICS.render_state.view_position.vz >> FIXED11_BITS;
    }
    if (rotation != NULL) {
        GRAPHICS.render_state.view_rotation = *rotation;
    }

    angles.x = GRAPHICS.render_state.view_rotation.vx;
    angles.y = -GRAPHICS.render_state.view_rotation.vy;
    angles.z = GRAPHICS.render_state.view_rotation.vz;
    matrix_set_rotation_xzy(&angles, &GRAPHICS.render_state.view_matrix);
    matrix_set_rotation_x(angles.x, &GRAPHICS.render_state.pitch_matrix);
}

void tmd_prepare_primitive_indices(TmdHeader *tmd)
{
    TmdObject *object;
    u8 *packet;
    TmdPrimitive *primitive;
    u32 objects_left;
    u32 primitives_left;
    TmdPacketHeader header;

    objects_left = tmd->object_count;
    object = TMD_OBJECTS(tmd);
    while (--objects_left != (u32)-1) {
        primitives_left = object->primitive_count;
        packet = TMD_SECTION(tmd, object->primitive_offset);
        while (--primitives_left != (u32)-1) {
            primitive = (TmdPrimitive *)TMD_PACKET_BODY(packet);
            header.word = *(u32 *)packet;
            packet = (u8 *)primitive + header.bytes.input_length * TMD_WORD_BYTES;
            switch (tmd_packet_kind(header.word)) {
            case TMD_MODE_F3:
            {
                primitive->f3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f3.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_G3:
            {
                primitive->g3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_FT3:
            {
                primitive->ft3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft3.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_GT3:
            {
                primitive->gt3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_F4:
            {
                primitive->f4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_G4:
            {
                primitive->g4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal3 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_FT4:
            {
                primitive->ft4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_GT4:
            {
                primitive->gt4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal3 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            }
        }
        object++;
    }
}

void tmd_register(u16 slot, TmdHeader *tmd)
{
    scene_display_sys.tmd_state.current_asset = scene_display_sys.tmd_state.slots[slot] = tmd;
    tmd_prepare_primitive_indices(tmd);
}

void tmd_set_slot(u16 slot, TmdHeader *tmd)
{
    scene_display_sys.tmd_state.slots[slot] = tmd;
}

/* Left empty in retail. */
void tmd_release_slot(void)
{
}

void tmd_project_vertices_with_fog(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    long perspective;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    remaining = count;
    if (scene_display_sys.render_grid.fog_near_distance >= 32000) {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            projected->depth_cue = 0;
            projected++;
            vertex++;
        }
    } else if (scene_display_sys.render_grid.fog_near_distance & FOG_NEAR_FLAG) {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            perspective -= 800;
            if (perspective < 0) {
                perspective = 0;
            }
            projected->depth_cue = (u16)perspective << 1;
            projected++;
            vertex++;
        }
    } else {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            if (perspective >= 2800) {
                perspective += (perspective - 2800) * 2;
            }
            projected->depth_cue = perspective;
            projected++;
            vertex++;
        }
    }
}

void tmd_project_vertices_mark_clipped(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    long perspective;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    remaining = count;
    if (scene_display_sys.render_grid.fog_near_distance >= 32000) {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            if (gte_flags != GTE_FLAG_IR0_SATURATED) {
                projected->sz = -1;
            }
            projected->depth_cue = 0;
            projected++;
            vertex++;
        }
    } else {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            if (gte_flags != GTE_FLAG_IR0_SATURATED) {
                projected->sz = -1;
            }
            if (perspective >= 2800) {
                perspective += (perspective - 2800) * 2;
            }
            projected->depth_cue = perspective;
            projected++;
            vertex++;
        }
    }
}

void tmd_transform_vertices(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    VECTOR transformed;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    for (remaining = count - 1; remaining != -1; remaining--) {
        RotTrans(vertex, &transformed, &gte_flags);
        projected->x = transformed.vx;
        projected->y = transformed.vy;
        projected->depth_cue = transformed.vz;
        projected->sz = transformed.vz >> TMD_DEPTH_SHIFT;
        projected++;
        vertex++;
    }
}

void tmd_transform_vertices_depth(s32 count, s16 depth)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    VECTOR transformed;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    for (remaining = count - 1; remaining != -1; remaining--) {
        RotTrans(vertex, &transformed, &gte_flags);
        projected->x = transformed.vx;
        projected->y = transformed.vy;
        projected->depth_cue = transformed.vz;
        projected->sz = depth;
        projected++;
        vertex++;
    }
}

void tmd_project_vertices(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    long perspective;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    for (remaining = count - 1; remaining != -1; remaining--) {
        projected->sz = RotTransPers(vertex, (long *)projected, &perspective, &gte_flags);
        projected->depth_cue = 0;
        projected++;
        vertex++;
    }
}

void render_enqueue_blended_tmd(u16 object_index, s32 depth_bias,
                                KF_ENUM_PARAM(RenderQueueMode, s32) render_mode)
{
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    u32 remaining;
    u16 blend_bits = KF_ENUM_ENCODE(u16, render_mode) << 5;

    object = tmd_get_object(object_index);
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        TmdPacketHeader header;
        u8 mode;
        TmdPrimitive *face;
        ScreenVertex *va;
        ScreenVertex *vb;
        ScreenVertex *vc;
        ScreenVertex *vd;
        s32 depth;
        s32 average;

        header.word = *(u32 *)packet;
        mode = header.word >> 24;
        packet += TMD_PACKET_HEADER_BYTES;
        face = (TmdPrimitive *)packet;
        switch (mode & TMD_MODE_MASK) {
        case TMD_MODE_FT3:
        {
            POLY_FT3 *prim;

            va = TMD_VERTEX(vertices, face->ft3.vertex0);
            vb = TMD_VERTEX(vertices, face->ft3.vertex1);
            vc = TMD_VERTEX(vertices, face->ft3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (POLY_FT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft3.clut;
            prim->tpage = (face->ft3.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(u16 *) &prim->u0 = face->ft3.uv0;
            *(u16 *) &prim->u1 = face->ft3.uv1;
            *(u16 *) &prim->u2 = face->ft3.uv2;
            NormalColorDpq(TMD_VECTOR(normals, face->ft3.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue) / 3,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 7);
            prim->code = TMD_MODE_FT3 | TMD_MODE_SEMI_TRANSPARENT;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        case TMD_MODE_GT3:
        {
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, face->gt3.vertex0);
            vb = TMD_VERTEX(vertices, face->gt3.vertex1);
            vc = TMD_VERTEX(vertices, face->gt3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt3.clut;
            prim->packed.tpage = (face->gt3.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->gt3.uv0;
            prim->packed.uv1 = face->gt3.uv1;
            prim->packed.uv2 = face->gt3.uv2;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt3.normal0),
                            TMD_VECTOR(normals, face->gt3.normal1),
                            TMD_VECTOR(normals, face->gt3.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            setlen(&prim->sdk, 9);
            prim->sdk.code = TMD_MODE_GT3 | TMD_MODE_SEMI_TRANSPARENT;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_GT4:
        {
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, face->gt4.vertex0);
            vb = TMD_VERTEX(vertices, face->gt4.vertex1);
            vc = TMD_VERTEX(vertices, face->gt4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->gt4.vertex3);
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt4.clut;
            prim->packed.tpage = (face->gt4.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->gt4.uv0;
            prim->packed.uv1 = face->gt4.uv1;
            prim->packed.uv2 = face->gt4.uv2;
            prim->packed.uv3 = face->gt4.uv3;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt4.normal0),
                            TMD_VECTOR(normals, face->gt4.normal1),
                            TMD_VECTOR(normals, face->gt4.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            NormalColorDpq(TMD_VECTOR(normals, face->gt4.normal3),
                           &map_textured_primitive_color, va->depth_cue,
                           &prim->packed.color3);
            setlen(&prim->sdk, 12);
            prim->sdk.code = TMD_MODE_GT4 | TMD_MODE_SEMI_TRANSPARENT;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_FT4:
        {
            POLY_FT4 *prim;

            va = TMD_VERTEX(vertices, face->ft4.vertex0);
            vb = TMD_VERTEX(vertices, face->ft4.vertex1);
            vc = TMD_VERTEX(vertices, face->ft4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->ft4.vertex3);
            prim = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft4.clut;
            prim->tpage = (face->ft4.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(long *) &prim->x3 = TMD_XY(vd);
            *(u16 *) &prim->u0 = face->ft4.uv0;
            *(u16 *) &prim->u1 = face->ft4.uv1;
            *(u16 *) &prim->u2 = face->ft4.uv2;
            *(u16 *) &prim->u3 = face->ft4.uv3;
            NormalColorDpq(TMD_VECTOR(normals, face->ft4.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue + vd->depth_cue) >> 2,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 9);
            prim->code = TMD_MODE_FT4 | TMD_MODE_SEMI_TRANSPARENT;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        }
        packet += TMD_PACKET_BODY_BYTES(header.word);
    }
}

void render_enqueue_textured_tmd(u16 object_index, s32 depth_bias)
{
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    TmdPacketHeader header;
    u32 remaining;

    object = tmd_get_object(object_index);
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        s32 mode;
        TmdPrimitive *face;
        ScreenVertex *va;
        ScreenVertex *vb;
        ScreenVertex *vc;
        ScreenVertex *vd;
        s32 depth;
        s32 average;

        header.word = *(u32 *)packet;
        mode = header.word >> 24;
        packet += TMD_PACKET_HEADER_BYTES;
        face = (TmdPrimitive *)packet;
        switch (mode & TMD_MODE_MASK) {
        case TMD_MODE_FT3:
        {
            POLY_FT3 *prim;

            va = TMD_VERTEX(vertices, face->ft3.vertex0);
            vb = TMD_VERTEX(vertices, face->ft3.vertex1);
            vc = TMD_VERTEX(vertices, face->ft3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (POLY_FT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft3.clut;
            prim->tpage = face->ft3.tpage;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(u16 *) &prim->u0 = face->ft3.uv0;
            *(u16 *) &prim->u1 = face->ft3.uv1;
            *(u16 *) &prim->u2 = face->ft3.uv2;
            NormalColorDpq(TMD_VECTOR(normals, face->ft3.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue) / 3,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 7);
            prim->code = mode;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        case TMD_MODE_GT3:
        {
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, face->gt3.vertex0);
            vb = TMD_VERTEX(vertices, face->gt3.vertex1);
            vc = TMD_VERTEX(vertices, face->gt3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt3.clut;
            prim->packed.tpage = face->gt3.tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->gt3.uv0;
            prim->packed.uv1 = face->gt3.uv1;
            prim->packed.uv2 = face->gt3.uv2;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt3.normal0),
                            TMD_VECTOR(normals, face->gt3.normal1),
                            TMD_VECTOR(normals, face->gt3.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            setlen(&prim->sdk, 9);
            prim->sdk.code = mode;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_GT4:
        {
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, face->gt4.vertex0);
            vb = TMD_VERTEX(vertices, face->gt4.vertex1);
            vc = TMD_VERTEX(vertices, face->gt4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->gt4.vertex3);
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt4.clut;
            prim->packed.tpage = face->gt4.tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->gt4.uv0;
            prim->packed.uv1 = face->gt4.uv1;
            prim->packed.uv2 = face->gt4.uv2;
            prim->packed.uv3 = face->gt4.uv3;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt4.normal0),
                            TMD_VECTOR(normals, face->gt4.normal1),
                            TMD_VECTOR(normals, face->gt4.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            NormalColorDpq(TMD_VECTOR(normals, face->gt4.normal3),
                           &map_textured_primitive_color, va->depth_cue,
                           &prim->packed.color3);
            setlen(&prim->sdk, 12);
            prim->sdk.code = mode;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_FT4:
        {
            POLY_FT4 *prim;

            va = TMD_VERTEX(vertices, face->ft4.vertex0);
            vb = TMD_VERTEX(vertices, face->ft4.vertex1);
            vc = TMD_VERTEX(vertices, face->ft4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->ft4.vertex3);
            prim = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft4.clut;
            prim->tpage = face->ft4.tpage;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(long *) &prim->x3 = TMD_XY(vd);
            *(u16 *) &prim->u0 = face->ft4.uv0;
            *(u16 *) &prim->u1 = face->ft4.uv1;
            *(u16 *) &prim->u2 = face->ft4.uv2;
            *(u16 *) &prim->u3 = face->ft4.uv3;
            NormalColorDpq(TMD_VECTOR(normals, face->ft4.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue + vd->depth_cue) >> 2,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 9);
            prim->code = mode;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        }
        packet += TMD_PACKET_BODY_BYTES(header.word);
    }
}

void render_enqueue_tmd_fixed_depth(u16 object_index, s32 blend_mode, s32 fixed_depth)
{
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    u32 remaining;

    object = tmd_get_object(object_index);
    blend_mode <<= 5;
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        TmdPacketHeader header;
        u8 mode;
        TmdPrimitive *face;
        ScreenVertex *va;
        ScreenVertex *vb;
        ScreenVertex *vc;
        ScreenVertex *vd;
        s32 depth_index;

        header.word = *(u32 *)packet;
        mode = header.word >> 24;
        packet += TMD_PACKET_HEADER_BYTES;
        face = (TmdPrimitive *)packet;
        switch (mode & TMD_MODE_MASK) {
        case TMD_MODE_GT3:
        {
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, face->gt3.vertex0);
            vb = TMD_VERTEX(vertices, face->gt3.vertex1);
            vc = TMD_VERTEX(vertices, face->gt3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt3.clut;
            prim->packed.tpage = (face->gt3.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_mode;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->gt3.uv0;
            prim->packed.uv1 = face->gt3.uv1;
            prim->packed.uv2 = face->gt3.uv2;
            NormalColorCol3(TMD_VECTOR(normals, face->gt3.normal0),
                            TMD_VECTOR(normals, face->gt3.normal1),
                            TMD_VECTOR(normals, face->gt3.normal2),
                            &map_textured_primitive_color,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            setlen(&prim->sdk, 9);
            prim->sdk.code = (mode & TMD_MODE_SEMI_TRANSPARENT) | TMD_MODE_GT3;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_GT4:
        {
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, face->gt4.vertex0);
            vb = TMD_VERTEX(vertices, face->gt4.vertex1);
            vc = TMD_VERTEX(vertices, face->gt4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->gt4.vertex3);
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt4.clut;
            prim->packed.tpage = (face->gt4.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_mode;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->gt4.uv0;
            prim->packed.uv1 = face->gt4.uv1;
            prim->packed.uv2 = face->gt4.uv2;
            prim->packed.uv3 = face->gt4.uv3;
            NormalColorCol3(TMD_VECTOR(normals, face->gt4.normal0),
                            TMD_VECTOR(normals, face->gt4.normal1),
                            TMD_VECTOR(normals, face->gt4.normal2),
                            &map_textured_primitive_color,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            NormalColorCol(TMD_VECTOR(normals, face->gt4.normal3),
                           &map_textured_primitive_color,
                           &prim->packed.color3);
            setlen(&prim->sdk, 12);
            prim->sdk.code = (mode & TMD_MODE_SEMI_TRANSPARENT) | TMD_MODE_GT4;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_G3:
        {
            POLY_G3 *prim;

            va = TMD_VERTEX(vertices, face->g3.vertex0);
            vb = TMD_VERTEX(vertices, face->g3.vertex1);
            vc = TMD_VERTEX(vertices, face->g3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (POLY_G3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_G3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            NormalColorCol3(TMD_VECTOR(normals, face->g3.normal0),
                            TMD_VECTOR(normals, face->g3.normal1),
                            TMD_VECTOR(normals, face->g3.normal2),
                            &face->g3.color,
                            (CVECTOR *)&prim->r0, (CVECTOR *)&prim->r1,
                            (CVECTOR *)&prim->r2);
            setlen(prim, 6);
            prim->code = TMD_MODE_G3;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)prim);
            }
            break;
        }
        case TMD_MODE_G4:
        {
            POLY_G4 *prim;

            va = TMD_VERTEX(vertices, face->g4.vertex0);
            vb = TMD_VERTEX(vertices, face->g4.vertex1);
            vc = TMD_VERTEX(vertices, face->g4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->g4.vertex3);
            prim = (POLY_G4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_G4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(long *) &prim->x3 = TMD_XY(vd);
            NormalColorCol3(TMD_VECTOR(normals, face->g4.normal0),
                            TMD_VECTOR(normals, face->g4.normal1),
                            TMD_VECTOR(normals, face->g4.normal2),
                            &face->g4.color,
                            (CVECTOR *)&prim->r0, (CVECTOR *)&prim->r1,
                            (CVECTOR *)&prim->r2);
            NormalColorCol(TMD_VECTOR(normals, face->g4.normal3),
                           &face->g4.color,
                           (CVECTOR *)&prim->r3);
            setlen(prim, 8);
            prim->code = TMD_MODE_G4;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)prim);
            }
            break;
        }
        }
        packet += TMD_PACKET_BODY_BYTES(header.word);
    }
}

void render_enqueue_map(u16 object_index)
{
    TmdObject *object;
    TmdPacketHeader header;
    u8 *normals;
    u8 *packet;
    u32 remaining;
    CVECTOR shade;
    ScreenVertex *va;
    ScreenVertex *vb;
    ScreenVertex *vc;
    ScreenVertex *vd;

    object = tmd_get_object(object_index);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    tmd_project_vertices_with_fog(object->vertex_count);
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;

        header.word = *(u32 *)packet;
        packet += TMD_PACKET_HEADER_BYTES;
        switch (header.bytes.mode & TMD_MODE_MASK) {
        case TMD_MODE_FT4:
        {
            TmdFt4 *face = (TmdFt4 *)packet;
            GpuGT4 *prim;
            s32 depth;

            va = TMD_VERTEX(vertices, face->vertex0);
            vb = TMD_VERTEX(vertices, face->vertex1);
            vc = TMD_VERTEX(vertices, face->vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            vd = TMD_VERTEX(vertices, face->vertex3);
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->clut;
            prim->packed.tpage = face->tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->uv0;
            prim->packed.uv1 = face->uv1;
            prim->packed.uv2 = face->uv2;
            prim->packed.uv3 = face->uv3;
            NormalColorCol(TMD_VECTOR(normals, face->normal),
                           &map_textured_primitive_color, &shade);
            DpqColor(&shade, va->depth_cue, &prim->packed.color0);
            DpqColor(&shade, vb->depth_cue, &prim->packed.color1);
            DpqColor(&shade, vc->depth_cue, &prim->packed.color2);
            DpqColor(&shade, vd->depth_cue, &prim->packed.color3);
            setlen(&prim->sdk, POLY_GT4_WORDS);
            prim->sdk.code = header.bytes.mode | TMD_MODE_GT4;
            depth = ((va->sz + vb->sz + vc->sz + vd->sz) >> 2) +
                MAP_OT_DEPTH_BIAS;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth],
                        (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_FT3:
        {
            TmdFt3 *face = (TmdFt3 *)packet;
            GpuGT3 *prim;
            s32 depth;

            va = TMD_VERTEX(vertices, face->vertex0);
            vb = TMD_VERTEX(vertices, face->vertex1);
            vc = TMD_VERTEX(vertices, face->vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->clut;
            prim->packed.tpage = face->tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->uv0;
            prim->packed.uv1 = face->uv1;
            prim->packed.uv2 = face->uv2;
            NormalColorCol(TMD_VECTOR(normals, face->normal),
                           &map_textured_primitive_color, &shade);
            DpqColor(&shade, va->depth_cue, &prim->packed.color0);
            DpqColor(&shade, vb->depth_cue, &prim->packed.color1);
            DpqColor(&shade, vc->depth_cue, &prim->packed.color2);
            setlen(&prim->sdk, POLY_GT3_WORDS);
            prim->sdk.code = header.bytes.mode | TMD_MODE_GT3;
            depth = (va->sz + vb->sz + vc->sz) / 3 + MAP_OT_DEPTH_BIAS;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth],
                        (void *)&prim->sdk);
            }
            break;
        }
        }
        packet += header.bytes.input_length * TMD_WORD_BYTES;
    }
}
