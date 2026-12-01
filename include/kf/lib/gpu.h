#ifndef LIB_GPU_H
#define LIB_GPU_H

/* ResetGraph modes used by the programs: a full reset at display start-up,
 * and mode 3, which reinitializes the GPU but keeps the display environment,
 * before an overlay hands over. */
enum {
    GPU_RESET_FULL = 0,
    GPU_RESET_KEEP_DISPLAY = 3
};

#endif
