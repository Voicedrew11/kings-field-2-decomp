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
