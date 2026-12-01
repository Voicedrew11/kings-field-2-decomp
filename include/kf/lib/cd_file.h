#ifndef CD_FILE_H
#define CD_FILE_H
#include <kf/lib/types.h>
#include <sys/types.h>

/* Result codes returned by cd_file_load_into. */
enum {
    CD_LOADED = 0,
    CD_NOT_FOUND = 1,
    CD_READ_FAILED = 3
};

extern char cd_path_prefix[5];
extern char cd_version_suffix[3];

int cd_file_load_into(u_long *destination, const char *relative_path);

#endif
