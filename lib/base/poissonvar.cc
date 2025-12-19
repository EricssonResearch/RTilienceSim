/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <sstream>
#include <cmath>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "poissonvar.hh"

PoissonVar::PoissonVar(sim_time mn)
{
  mean = mn;
}

sim_time PoissonVar::sample(void)
{
  static const double EULER = 2.71828182845904523536;
  double r = internal_rand();
  double cumulative = 0;
  int n = 0;

  while(cumulative < r) {
    cumulative += pow(EULER, -mean) * (pow(mean, n) / fact(n));
    n++;
  }
	
  return n;
}

long long int PoissonVar::fact(unsigned int n)
{
  long long int res = 1;
  unsigned int i;

  for(i = 2; i <= n; i++) {
    res = i * res;
  }
	
  return res;
}

void PoissonVar::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "PoissonVar";
}
