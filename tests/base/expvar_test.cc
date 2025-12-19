/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <string>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "exponentialvar.hh"
#include "statobject.hh"
#include "stat.hh"
#include "valobject.hh"
#include "valstat.hh"

int main(int argc, char *argv[])
{
  RandomVar *v;
  unsigned int n_samples = 1000000;
  unsigned int i;
  ValueStat s;

  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <rate>" << std::endl;

    return -1;
  }
  if (argc > 2) {
    std::cerr << "Setting seed to " << atoi(argv[2]) << std::endl;
    srand(atoi(argv[2]));
  }
  v = new ExponentialVar(std::stod(argv[1]));
  for (i = 0; i < n_samples; i++) {
    sim_time val = v->sample();

    std::cout << val << std::endl;
    s.insert(val);
  }
  std::cout << "#Average: " << s.getAverage() << std::endl;

  return 0;
}
