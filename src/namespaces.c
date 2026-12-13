#include "namespaces.h"
#include "private_data.h"

#include <kubernetes/api/CoreV1API.h>
#include <kubernetes/model/v1_namespace_list.h>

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

