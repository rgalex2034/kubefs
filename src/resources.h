#include "fuse_version.h"
#include <fuse3/fuse.h>

int getattr_resource(const char* path, struct stat* stbuf, struct fuse_file_info* info);
int readdir_resources(void* buff, fuse_fill_dir_t fill_dir);
