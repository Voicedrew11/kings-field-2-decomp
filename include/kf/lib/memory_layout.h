#ifndef MEMORY_LAYOUT_H
#define MEMORY_LAYOUT_H

/* Fixed main-RAM capacity, independent of image/arena placement policy. */
enum {
    MAIN_RAM_MEGABYTES = 2,
    MAIN_RAM_BYTES = 0x200000
};

#endif
