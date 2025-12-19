/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <map>
#include <cmath>

#include "statobject.hh"
#include "distribution.hh"

void Distribution::submit(sim_time val)
{
  sim_time x = val - base;

  if (scale != 1) {
    int m = (int)x % scale;

    if (m < 0) m += scale;
    if (m) x += (scale - m);
    x += base;
    if (base == 0) x /= scale;
  }
  n++;

  std::map<sim_time, unsigned long long int>::iterator i = map.find(x);
  if (i == map.end()) {
    map[x] = 1;
  } else {
    i->second++;
  }
}

double Distribution::getP(sim_time x)
{
  std::map<sim_time, unsigned long long int>::iterator i = map.find(x);
  if (i != map.end()) {
    return (double)i->second / (double)n;
  }

  return 0;
}

double Distribution::getDKW_epsilon(double conf)
{
  const double alpha = 1 - conf;

  return sqrt((log(2 / alpha) / (2 * n)));
}

Distribution::~Distribution()
{
}
