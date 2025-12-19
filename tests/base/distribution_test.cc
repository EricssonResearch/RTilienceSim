/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "statobject.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "valdistribution.hh"

struct lambda_print {
  public:
    bool operator()(sim_time v, long long int, double p) {
      std::cout << "P(" << v << ") = " << p << std::endl;

      return true;
    };
};

int main()
{
  int samples[] = {0, 1, 0, 100, 50, 50, 50, 75, -1};
  int i;
  ValueDistribution d;

  for (i = 0; samples[i] >= 0; i++) {
    d.insert(samples[i]);
  }
  
  for (i = 0; i < 200; i++) {
    if (d.getP(i)) {
      std::cout << "P(" << i << ") = " << d.getP(i) << std::endl;
    }
  }

  std::cout << "---\n";
  d.process(lambda_print());

  return 0;
}
