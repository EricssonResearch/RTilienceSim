/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <sstream>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "uniformvar.hh"

UniformVar::UniformVar(int lowbound, int upbound) 
{
  lowerbound = lowbound;
  upperbound = upbound;
}

sim_time UniformVar::sample(void)
{
  return internal_rand() * (upperbound - lowerbound) + lowerbound;
}

void UniformVar::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "[" << lowerbound << "," << upperbound << "]";
}

ClonableObject *UniformVar::clone(ObjectCache *)
{
  return new UniformVar(lowerbound, upperbound);
}
