/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cassert>

static inline void assert_x(__attribute__((unused)) sim_time &a, __attribute__((unused)) sim_time b)
{
  __attribute__((unused)) const double epsilon = 0.00001;

  assert(a > b - epsilon && a < b + epsilon);
  a = b;
}

static inline void assert_nx(__attribute__((unused)) sim_time a, __attribute__((unused)) sim_time b)
{
  __attribute__((unused)) const double epsilon = 0.00001;

  assert(a < b - epsilon || a > b + epsilon);
}

static inline void assert_ge_x(sim_time &a, sim_time b)
{
  __attribute__((unused)) const double epsilon = 0.00001;

  assert(a > b -epsilon);
  if (a < b) a = b;
}
