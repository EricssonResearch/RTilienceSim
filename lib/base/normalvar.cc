/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <sstream>
#include <cmath>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "normalvar.hh"

NormalVar::NormalVar(sim_time mn, sim_time stdev)
{
  mean = mn;
  stddev = stdev;
}

sim_time NormalVar::sample(void)
{
  static const double pi = 3.14159265359;
  double r1 = internal_rand();
  double r2 = internal_rand();
  double z = sqrt(-2 * log(r1)) *cos(2 * pi * r2) ; 
	
  return z * stddev + mean;
}

void NormalVar::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "NormalVar(" << mean << "," << stddev << ")";
}
