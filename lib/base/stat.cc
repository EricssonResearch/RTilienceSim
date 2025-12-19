/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <math.h>

extern "C" {
#include "t_student.h"
}
#include "statobject.hh"
#include "stat.hh"

Stat::Stat(void)
{
  avg = 0;
  m2  = 0;
  max = 0;
  min = 0;
  n   = 0;
}

void Stat::submit(sim_time val)
{
  sim_time delta;

  if ((n == 0) || (min > val)) {
    min = val;
  }
    
  if (max < val) {
    max = val;
  }

  n++;
  delta = val - avg;
  avg = avg + delta / n;
  m2 = m2 + delta * (val - avg);
}

sim_time Stat::getAverage(void) const
{
  return avg;
}

sim_time Stat::getVariance(void) const
{
  if (n < 1) return -1;

  return m2 / (n - 1);
}

sim_time Stat::getMax(void) const
{
  return max;
}

sim_time Stat::getMin(void) const
{
  return min;
}

sim_time Stat::getConfidence(int conf) const
{
  return get_student(n, conf) * sqrt(getVariance());
}

long long int Stat::getNum(void) const
{
  return n;
}
