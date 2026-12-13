#include <kubernetes/model/v1_namespace_list.h>
#include <stdlib.h>
#define FUSE_USE_VERSION 35

#include <fcntl.h>
#include <string.h>
#include <stdio.h>
#include <regex.h>

#include <fuse3/fuse.h>

#include <kubernetes/config/kube_config.h>
#include <kubernetes/include/apiClient.h>
#include <kubernetes/api/CoreV1API.h>
#include <kubernetes/include/list.h>
#include <kubernetes/model/v1_namespace.h>

struct kube_data {
  char *basePath;
  sslConfig_t *sslConfig;
  list_t *apiKeys;
  apiClient_t *apiClient;
};

int readdir_namespaces(void* buff, fuse_fill_dir_t fill_dir);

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

  int deep_count = 0;

  for (const char *c = path; *c; c++) {
    if (*c == '/') deep_count++;
  }

  if (deep_count <= 3)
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

  if (strcmp(path, "/") == 0)
  {
    printf("[readdir]: Going for namespaces\n");
    readdir_namespaces(buff, fill_dir);
  }

  return 0;
}

int readdir_namespaces(void* buff, fuse_fill_dir_t fill_dir)
{
  printf("[readdir][namespace] Getting FUSE context.\n");
  struct fuse_context *ctx = fuse_get_context();
  printf("[readdir][namespace] Accessing private data.\n");
  struct kube_data *kdata = ctx->private_data;

  printf("[readdir][namespace] Mounting dot folders.\n");
  fill_dir(buff, ".", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  fill_dir(buff, "..", NULL, 0, FUSE_FILL_DIR_DEFAULTS);

  printf("[readdir][namespace] reading namespaces %ld\n", kdata->apiClient->response_code);

  v1_namespace_list_t *ns_list = CoreV1API_listNamespace(
    kdata->apiClient, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
  );

  printf("[readdir][namespace] return code %ld\n", kdata->apiClient->response_code);

  if (ns_list)
  {
    listEntry_t *entry = NULL;
    list_ForEach(entry, ns_list->items) {
      v1_namespace_t *ns = entry->data;
      fill_dir(buff, ns->metadata->name, NULL, 0, FUSE_FILL_DIR_DEFAULTS);
    }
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
