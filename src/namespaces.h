#include "fuse_version.h"
#include <fuse3/fuse.h>

int getattr_namespace(const char* path, struct stat* stbuf, struct fuse_file_info* info);
int readdir_namespaces(void* buff, fuse_fill_dir_t fill_dir);
