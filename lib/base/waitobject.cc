/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "statobject.hh"
#include "stat.hh"
#include "waitobject.hh"

int WaitObject::start(sim_time t)
{
  if (start_time >= 0) {
    return -1;
  }
  start_time = t;

  return 0;
}

sim_time WaitObject::end(sim_time t)
{
  sim_time res;

  if (start_time < 0) {
    return -1;
  }
  if (start_time > t) {
    return -2;
  }
  res = t - start_time;
  submit(res);
  start_time = -1;

  return res;
}

