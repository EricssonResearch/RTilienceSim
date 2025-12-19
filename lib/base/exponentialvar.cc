/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <sstream>
#include <cmath>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "exponentialvar.hh"

ExponentialVar::ExponentialVar(double rt, double sc): rate(rt), scale(sc)
{
}

sim_time ExponentialVar::sample(void)
{
  double r = internal_rand();

  return -log(r) / rate * scale;
}

void ExponentialVar::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "ExpVar(" << rate << ")";
}

ClonableObject *ExponentialVar::clone(ObjectCache *cache)
{
  ExponentialVar *res = new ExponentialVar(rate, scale);

  cache->insert(this, res);

  return res;
}
