#include "namespaces.h"
#include "private_data.h"
#include "utilities.h"

#include <curl/curl.h>
#include <kubernetes/model/v1_namespace.h>
#include <kubernetes/model/v1_namespace_list.h>
#include <stdio.h>
#include <kubernetes/api/CoreV1API.h>

int getattr_namespace (const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  (void)info;

  printf("[getattr][namespace] Setting up attributes for %s\n", path);

  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  char namespace[64];
  int parsed = sscanf(path, "/%63[^/]", namespace);

  if (parsed < 1)
  {
    printf("[getattr][namespace] Unable to parse namespace name.\n");
    return -ENOENT;
  }

  v1_namespace_t *ns = CoreV1API_readNamespace(kdata->apiClient, namespace, NULL);
  if (ns != NULL)
  {
    stbuf->st_mode = S_IFDIR | 0755;
    stbuf->st_nlink = 2;
    stbuf->st_mtim.tv_sec = parse_iso8601(ns->metadata->creation_timestamp);
  }
  // Namespace not found, just skip it
  else
  {
    return from_http_status_to_error(kdata->apiClient->response_code);
  }

  v1_namespace_free(ns);
  return 0;
}

int readdir_namespaces(void* buff, fuse_fill_dir_t fill_dir)
{
  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  printf("[readdir][namespace] Mounting dot folders.\n");
  fill_dir(buff, ".", NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  fill_dir(buff, "..", NULL, 0, FUSE_FILL_DIR_DEFAULTS);

  printf("[readdir][namespace] reading namespaces %ld\n", kdata->apiClient->response_code);

  v1_namespace_list_t *ns_list = CoreV1API_listNamespace(
    kdata->apiClient, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL
  );

  printf("[readdir][namespace] return code %ld\n", kdata->apiClient->response_code);

  if (!ns_list)
  {
    return from_http_status_to_error(kdata->apiClient->response_code);
  }

  listEntry_t *entry = NULL;
  list_ForEach(entry, ns_list->items) {
    v1_namespace_t *ns = entry->data;
    fill_dir(buff, ns->metadata->name, NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  }

  v1_namespace_list_free(ns_list);
  return 0;
}

