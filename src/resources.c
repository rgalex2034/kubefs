#include "resources.h"
#include "private_data.h"
#include "utilities.h"
#include <kubernetes/api/CoreV1API.h>
#include <string.h>

int getattr_resource(const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  (void)info;

  printf("[getattr][resource] Setting up attributes for %s\n", path);

  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  char _[64];
  char res_name[64];
  if (sscanf(path, "/%63[^/]/%63[^/]", _, res_name) < 2)
  {
    return -ENOENT;
  }

  stbuf->st_nlink = 2;
  stbuf->st_mode = S_IFDIR | 0755;

  v1_api_resource_list_t *resource_list = CoreV1API_getAPIResources(kdata->apiClient);

  if (resource_list == NULL)
  {
    return from_http_status_to_error(kdata->apiClient->response_code);
  }

  listEntry_t *entry;
  list_ForEach(entry, resource_list->resources)
  {
    v1_api_resource_t *res = entry->data;
    if (
      strcmp(res->name, res_name) == 0
      && res->namespaced == 1
    )
    {
      v1_api_resource_list_free(resource_list);
      return 0;
    }
  }

  v1_api_resource_list_free(resource_list);
  return -ENOENT;
}

int readdir_resources(void* buff, fuse_fill_dir_t fill_dir)
{
  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  printf("[readdir][resources] Mounting dot folders.\n");
  fill_dir(buff, ".", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  fill_dir(buff, "..", NULL, 0, FUSE_FILL_DIR_DEFAULTS);

  v1_api_resource_list_t *resource_list = CoreV1API_getAPIResources(kdata->apiClient);
  if (resource_list != NULL)
  {
    listEntry_t *entry;
    list_ForEach(entry, resource_list->resources)
    {
      v1_api_resource_t *res = entry->data;
      if (
        // Skip namespace resource, already resolved through parent
        // folder.
        res->namespaced == 1
        // Some comples sub resource are presented as path with slashes,
        // like "pods/status", which we do not want. We want to print
        // root resources and thus, must not contain any slash.
        && strstr(res->name, "/") == NULL
      )
      {
        printf("[readdir][resources] Setting resourse %s.\n", res->name);
        fill_dir(buff, res->name, NULL, 0, FUSE_FILL_DIR_DEFAULTS);
      }
    }

    v1_api_resource_list_free(resource_list);
  }

  return 0;
}
