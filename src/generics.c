#include "generics.h"
#include "utilities.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <kubernetes/include/generic.h>
#include <json-c/json.h>

#include "private_data.h"

struct kpath_info {
  char ns[64];
  char kind[254];
  char object[254];
};

struct kpath_info default_kpath = {0};

int parse_kpath(const char* path, struct kpath_info* info) {
  *info = default_kpath;
  return sscanf(path, "/%63[^/]/%253[^/]/%253[^/]", info->ns, info->kind, info->object);
}

int getattr_generic(const char* path, struct stat* stbuf, struct fuse_file_info* info)
{
  (void)path;
  (void)info;
  struct kpath_info kpath;

  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  if (parse_kpath(path, &kpath) < 2)
  {
    printf("[getattr][generics] Can't parse path.\n");
    return -ENOENT;
  }

  stbuf->st_mode = S_IFREG | 0666;
  stbuf->st_nlink = 1;

  genericClient_t* gclient = genericClient_create(kdata->apiClient, "", "v1", kpath.kind);

  char *json_string = Generic_readNamespacedResource(gclient, kpath.ns, kpath.object);
  if (json_string == NULL)
  {
    genericClient_free(gclient);
    return from_http_status_to_error(kdata->apiClient->response_code);
  }

  json_object *root = json_tokener_parse(json_string);

  json_object *jkind = json_object_object_get(root, "kind");
  const char *kind = json_object_get_string(jkind);
  if (strcmp(kind, "Status") == 0)
  {
    json_object *jcode = json_object_object_get(root, "code");
    int code = json_object_get_int(jcode);
    if (code == 0)
    {
      return -ENOENT;
    }
    return from_http_status_to_error(code);
  }

  json_object *metadata = json_object_object_get(root, "metadata");
  json_object *jcreationTimestamp = json_object_object_get(metadata, "creationTimestamp");
  const char *creationTimestamp = json_object_get_string(jcreationTimestamp);

  stbuf->st_mtim.tv_sec = parse_iso8601(creationTimestamp);

  json_object_put(root);
  free(json_string);
  genericClient_free(gclient);

  return 0;
}

int readdir_generics(const char* path, void* buff, fuse_fill_dir_t fill_dir)
{
  struct kpath_info path_info;

  if (parse_kpath(path, &path_info) < 2)
  {
    printf("[readdir][generics] Can't parse path.\n");
    return -ENOENT;
  }

  struct fuse_context *ctx = fuse_get_context();
  struct kube_data *kdata = ctx->private_data;

  printf("[readdir][generics] Requesting for ns:%s kind:%s\n", path_info.ns, path_info.kind);

  genericClient_t* gclient = genericClient_create(kdata->apiClient, "", "v1", path_info.kind);

  char *json_string = Generic_listNamespaced(gclient, path_info.ns, NULL);
  if (json_string == NULL)
  {
    genericClient_free(gclient);
    return from_http_status_to_error(kdata->apiClient->response_code);
  }

  json_object *root = json_tokener_parse(json_string);

  json_object *jkind = json_object_object_get(root, "kind");
  const char *kind = json_object_get_string(jkind);
  if (strcmp(kind, "Status") == 0)
  {
    json_object *jcode = json_object_object_get(root, "code");
    int code = json_object_get_int(jcode);
    if (code == 0)
    {
      return -ENOENT;
    }
    return from_http_status_to_error(code);
  }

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
