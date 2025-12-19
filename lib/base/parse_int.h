/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <stdlib.h>
#include <errno.h>
#include <stdbool.h>

extern inline bool parse_int(const char *str, int *out)
{
  char *endptr;
  int res, old_errno;

  old_errno = errno;
  errno = 0;

  res = strtol(str, &endptr, 10);
  // Check for errors
  if (errno != 0) {
    return false;
  }

  if (endptr == str) {
     return false;
  }

  if (*endptr != 0) {
    return false;
  }

  *out = res;
  errno = old_errno;
  
  return true;
}

extern inline int parse_uint(const char *s)
{
  int res;

  if (!parse_int(s, &res)) {
    return -1;
  }

  return res;
}
