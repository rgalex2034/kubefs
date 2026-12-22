#include "generics.h"
#include "utilities.h"

#include <stdio.h>
#include <sys/stat.h>
#include <kubernetes/include/generic.h>
#include <json-c/json.h>

#include "private_data.h"

int getattr_generic(const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  (void)path;
  (void)info;

  stbuf->st_mode = S_IFREG | 0666;
  stbuf->st_nlink = 1;
  return 0;
}

int readdir_generics(const char* path, void* buff, fuse_fill_dir_t fill_dir)
{
  char ns[64];
  char kind[64];

  if (sscanf(path, "/%63[^/]/%63[^/]", ns, kind) < 2)
  {
    printf("[readdir][generics] Can't parse path.\n");
    return -ENOENT;
  }

  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  printf("[readdir][generics] Requesting for ns:%s kind:%s\n", ns, kind);

  genericClient_t* gclient = genericClient_create(kdata->apiClient, "", "v1", kind);

  char *json_string = Generic_listNamespaced(gclient, ns, NULL);
  if (json_string == NULL)
  {
    genericClient_free(gclient);
    return from_http_status_to_error(kdata->apiClient->response_code);
  }

  json_object *root = json_tokener_parse(json_string);
  json_object *items = json_object_object_get(root, "items");

  int length = json_object_array_length(items);
  for (int i = 0; i < length; i++)
  {
    json_object *item = json_object_array_get_idx(items, i);
    json_object *metadata = json_object_object_get(item, "metadata");
    json_object *jname = json_object_object_get(metadata, "name");
    const char *name = json_object_get_string(jname);
    printf("[readdir][generics] Found name: %s\n", name);
    fill_dir(buff, name, NULL, 0, FUSE_FILL_DIR_DEFAULTS);
  }

  json_object_put(root);
  free(json_string);
  genericClient_free(gclient);

  return 0;
}
