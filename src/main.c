#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "fuse_version.h"
#include "private_data.h"
#include "namespaces.h"

#include <fuse3/fuse.h>
#include <kubernetes/config/kube_config.h>

int count_slashes(const char* path)
{
  int slash_count = 0;

  for (const char *c = path; *c; c++) {
    if (*c == '/') slash_count++;
  }

  return slash_count;
}

void* init_h (struct fuse_conn_info *conn, struct fuse_config *conf)
{
  printf("[init] Initializing Kube FS\n");

  struct kube_data *kdata = malloc(sizeof(struct kube_data));

  if (kdata == NULL)
  {
    fprintf(stderr, "[init] Can't allocate kube_data configuration.\n");
    exit(-1);
  }

  int rc = load_kube_config(&kdata->basePath, &kdata->sslConfig, &kdata->apiKeys, NULL);
  if (rc != 0)
  {
    fprintf(stderr, "[init] Can't load kubernetes configuration.");
    exit(-1);
  }

  apiClient_t *apiClient = apiClient_create_with_base_path(kdata->basePath, kdata->sslConfig, kdata->apiKeys);
  if (!apiClient)
  {
    fprintf(stderr, "[init] Can't initialize kubernetes API client.");
    exit(-1);
  }

  kdata->apiClient = apiClient;

  return kdata;
}

int getattr_h (const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  printf("[getattr]: Resolving for path %s\n", path);

  memset(stbuf, 0, sizeof(struct stat));

  int slash_count = count_slashes(path);

  if (slash_count == 1)
  {
    return getattr_namespace(path, stbuf, info);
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

  int slash_count = count_slashes(path);

  if (slash_count == 1 && strlen(path) == 1)
  {
    printf("[readdir]: Listing namespaces\n");
    readdir_namespaces(buff, fill_dir);
  }

  return 0;
}

int main(int argc, char* argv[])
{
  const struct fuse_operations op = {
    .init = &init_h,
    .getattr = &getattr_h,
    .opendir = &opendir_h,
    .readdir = &readdir_h,
  };

  int exitcode = fuse_main(argc, argv, &op, NULL);

  return exitcode;
}
