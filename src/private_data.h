#include <kubernetes/include/apiClient.h>
#include <kubernetes/include/list.h>

struct kube_data {
  char *basePath;
  sslConfig_t *sslConfig;
  list_t *apiKeys;
  apiClient_t *apiClient;
};
