#include "time.h"
#include <stdio.h>

time_t parse_iso8601(const char *date)
{
  struct tm time = {0};

  int count = sscanf(
    date,
    "%4d-%2d-%2dT%2d:%2d:%dZ",
    &time.tm_year,
    &time.tm_mon,
    &time.tm_mday,
    &time.tm_hour,
    &time.tm_min,
    &time.tm_sec
  );

  if (count < 6)
  {
    return -1;
  }

  time.tm_mon  -= 1;
  time.tm_year -= 1900;
  time.tm_isdst = -1;

  return mktime(&time) - timezone;
}
