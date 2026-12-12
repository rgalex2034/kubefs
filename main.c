#define FUSE_USE_VERSION 35

#include <fcntl.h>
#include <string.h>
#include <stdio.h>

#include <fuse3/fuse.h>

#include <kubernetes/config/kube_config.h>
#include <kubernetes/include/apiClient.h>
#include <kubernetes/include/list.h>

struct kube_data {
  char *basePath;
  sslConfig_t *sslConfig;
  list_t *apiKeys;
};

int getattr_h (const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  printf("[getattr]: Resolving for path %s\n", path);

  memset(stbuf, 0, sizeof(struct stat));

  if (strcmp(path, "/") == 0)
  {
    stbuf->st_mode = S_IFDIR | 0755;
    stbuf->st_nlink = 2;
  } else {
    stbuf->st_mode = S_IFREG | 0755;
    stbuf->st_nlink = 1;
  }
  return 0;
}

int opendir_h (const char* path, struct fuse_file_info* info)
{
  printf("[opendir]: Resolving for path %s\n", path);
  return 0;
}

int readdir_h (
  const char* path,
  void* buff,
  fuse_fill_dir_t fill_dir,
  off_t offset,
  struct fuse_file_info* info,
  enum fuse_readdir_flags flags
)
{
  printf("[readdir]: Resolving for path %s\n", path);

  fill_dir(buff, ".", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  fill_dir(buff, "..", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  fill_dir(buff, "first_item", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  fill_dir(buff, "second_item", NULL, 0, FUSE_FILL_DIR_DEFAULTS);

  return 0;
}

int main(int argc, char* argv[])
{
  printf("Starting Kube FS\n");

  const struct fuse_operations op = {
    .getattr = &getattr_h,
    .opendir = &opendir_h,
    .readdir = &readdir_h,
  };

  int exitcode = fuse_main(argc, argv, &op, NULL);

  return exitcode;
}
