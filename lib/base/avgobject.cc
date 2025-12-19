/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "statobject.hh"
#include "stat.hh"
#include "avgobject.hh"

int AvgObject::inc(void)
{
  return ++cnt;
}

int AvgObject::reset(void)
{
  int res = cnt;

  submit(cnt);
  cnt = 0;

  return res;
}

