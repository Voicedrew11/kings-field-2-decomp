#ifndef KF_AREA_FDAT23_H
#define KF_AREA_FDAT23_H
#include <kf/game/actor.h>
#include <kf/game/animation.h>
#include <kf/lib/enum.h>
#include <kf/lib/types.h>

#define AREA_TARGET_FLY_HOME enum_decode<ActorTargetType>(0x81)
#define AREA_TARGET_EAT_EFFECT enum_decode<ActorTargetType>(0x82)
#define AREA_TARGET_FACE_PLAYER enum_decode<ActorTargetType>(0x83)
#define AREA_TARGET_BITE enum_decode<ActorTargetType>(0x84)

typedef struct AreaTargetHomeParams {
    u16 arrive_distance;
    u16 max_speed;
    u16 acceleration;
} AreaTargetHomeParams;

typedef struct AreaTargetSeekParams {
    u16 reach;
} AreaTargetSeekParams;

typedef struct AreaTargetFaceParams {
    u16 turn_speed;
    AnimationClip turn_right;
    AnimationClip turn_left;
} AreaTargetFaceParams;

typedef struct AreaTargetBiteParams {
    u8 unused_0;
    u8 motion_decay;
    u8 reach_64ths;
    u8 height_32nds;
    u8 unused_4;
    u8 damage_flags;
    u16 damage[3];
    u16 vertex_list;
} AreaTargetBiteParams;

typedef union AreaTargetParams {
    AreaTargetSeekParams seek;
    AreaTargetHomeParams home;
    AreaTargetFaceParams face;
    AreaTargetBiteParams bite;
} AreaTargetParams;

typedef struct AreaTarget {
    u8 head[0x0c];
    AreaTargetParams params;
} AreaTarget;
typedef char area_target_params_offset[offsetof(AreaTarget, params) == 0x0c ? 1 : -1];

#endif
