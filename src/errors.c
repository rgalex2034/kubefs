#include "errors.h"
#include <errno.h>

int from_http_status_to_error(long status)
{
  switch (status) {
    case 200:
    case 201:
      return 0;
    case 401:
    case 403:
      return -EACCES;
    case 404:
      return -ENOENT;
    case 405:
      return -EPERM;
    case 429:
      return -EAGAIN;
    default:
      return -EIO;
  }
}
