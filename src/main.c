#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "fuse_version.h"
#include "private_data.h"
#include "namespaces.h"
#include "resources.h"
#include "generics.h"
#include "utilities.h"

#include <fuse3/fuse.h>
#include <kubernetes/config/kube_config.h>
#include <kubernetes/include/apiClient.h>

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
  (void)conn;
  (void)conf;

  printf("[init] Initializing Kube FS\n");

  struct kube_data *kdata = calloc(1, sizeof(struct kube_data));

  if (kdata == NULL)
  {
    fprintf(stderr, "[init] Can't allocate kube_data configuration.\n");
    fuse_exit(fuse_get_context()->fuse);
    return NULL;
  }

  int rc = load_kube_config(&kdata->basePath, &kdata->sslConfig, &kdata->apiKeys, NULL);
  if (rc != 0)
  {
    fprintf(stderr, "[init] Can't load kubernetes configuration.");
    fuse_exit(fuse_get_context()->fuse);
    return NULL;
  }

  apiClient_t *apiClient = apiClient_create_with_base_path(kdata->basePath, kdata->sslConfig, kdata->apiKeys);
  if (!apiClient)
  {
    fprintf(stderr, "[init] Can't initialize kubernetes API client.");
    fuse_exit(fuse_get_context()->fuse);
    return NULL;
  }

  kdata->apiClient = apiClient;

  return kdata;
}

void destroy_h(void *private_data)
{
  printf("[destroy] Cleaning up.\n");

  if (private_data == NULL)
  {
    return;
  }

  struct kube_data *kdata = private_data;
  apiClient_free(kdata->apiClient);
  free_client_config(kdata->basePath, kdata->sslConfig, kdata->apiKeys);
  free(kdata);
}

int getattr_h (const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  printf("[getattr]: Resolving for path %s\n", path);

  memset(stbuf, 0, sizeof(struct stat));

  int slash_count = count_slashes(path);

  // Root
  if (strcmp(path, "/") == 0) {
    stbuf->st_mode = S_IFDIR | 0755;
    stbuf->st_nlink = 2;
  }
  // First folder is a namespace
  else if (slash_count == 1)
  {
    return getattr_namespace(path, stbuf, info);
  }
  // Next folder lists the resource kinds
  else if (slash_count == 2)
  {
    return getattr_resource(path, stbuf, info);
  }
  else if (slash_count == 3)
  {
    return getattr_generic(path, stbuf, info);
  }
  // Does not exists
  else
  {
    return -ENOENT;
  }

  return 0;
}

int opendir_h (const char* path, struct fuse_file_info* info)
{
  (void)info;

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
  (void)offset;
  (void)info;
  (void)flags;

  printf("[readdir]: Resolving for path %s\n", path);

  int slash_count = count_slashes(path);

  // When listing root, return namespaces
  if (slash_count == 1 && strlen(path) == 1)
  {
    printf("[readdir]: Listing namespaces\n");
    return readdir_namespaces(buff, fill_dir);
  }
  // When listing a namespace, return resource kinds
  else if (slash_count == 1)
  {
    printf("[readdir]: Listing resource kinds\n");
    return readdir_resources(buff, fill_dir);
  }
  // When lsiting a specific object, return generic
  else if (slash_count == 2)
  {
    printf("[readdir]: Listing generic\n");
    return readdir_generics(path, buff, fill_dir);
  }

  return 0;
}

int main(int argc, char* argv[])
{
  apiClient_setupGlobalEnv();

  const struct fuse_operations op = {
    .init = &init_h,
    .destroy = &destroy_h,
    .getattr = &getattr_h,
    .opendir = &opendir_h,
    .readdir = &readdir_h,
  };

  int exitcode = fuse_main(argc, argv, &op, NULL);

  apiClient_unsetupGlobalEnv();

  return exitcode;
}
