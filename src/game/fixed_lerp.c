#include <kf/lib/types.h>
#include <kf/lib/math.h>
#include <psyq/libc.h>
#include <kf/game/render_model.h>

enum {
    RANDOM_TRIANGULAR_CENTER = 0x8000,
    LERP_HALFWORD_COUNT = 9
};

s32 random_triangular_scaled(s32 amplitude)
{
    s32 first = rand();
    s32 second = rand();

    return ((first + second) * amplitude) >> 15;
}

s32 random_centered_triangular_scaled(s32 amplitude)
{
    s32 first = rand();
    s32 second = rand();

    return ((first + second - RANDOM_TRIANGULAR_CENTER) * amplitude) >> 15;
}

s32 fixed_lerp_q12(s32 start, s32 end, s32 fraction)
{
    return (((end - start) * fraction) >> FIXED12_BITS) + start;
}

s32 angle_lerp_shortest_q12(s32 start, s32 end, s32 fraction)
{
    s32 delta = ((s16)end - (s16)start) & ANGLE_WRAP_MASK;

    if (delta > ANGLE_HALF_TURN) {
        delta -= ANGLE_FULL_TURN;
    }
    return (start + ((delta * fraction) >> FIXED12_BITS)) & ANGLE_WRAP_MASK;
}

void fixed_lerp_nine_halfwords_q12(const s16 *start, const s16 *end, s16 *output, s16 fraction)
{
    const s16 *source = start;
    const s16 *target = end;
    s16 *destination = output;
    s32 index;

    for (index = LERP_HALFWORD_COUNT - 1; index != -1; index--) {
        s16 source_value = *source++;
        s16 target_value = *target++;
        s32 delta = target_value - source_value;

        *destination++ = source_value + ((delta * fraction) >> FIXED12_BITS);
    }
}
