/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "statobject.hh"
#include "stat.hh"
#include "avgobject.hh"
#include "avgstat.hh"

int main()
{
  int cnts[] = {3, 5, 12, 6, 17, 2, 0};
  int i;
  AvgStat as;

  std::cout << "Testing avg statistics...\n";
  for (i = 0; cnts[i] > 0; i++) {
    int j;

    std::cout << "Cnt " << cnts[i] << "... ";
    for (j = 0; j < cnts[i]; j++) {
      as.inc();
    }
    as.reset();
  }

  std::cout << "Min counter: "             << as.getMin()          << std::endl;
  std::cout << "Max counter: "             << as.getMax()          << std::endl;
  std::cout << "Avg counter: "             << as.getAverage()      << std::endl;
  std::cout << "Variance: "                << as.getVariance()     << std::endl;
  std::cout << "90% confidence interval: " << as.getConfidence(90) << std::endl;
  std::cout << "95% confidence interval: " << as.getConfidence(95) << std::endl;

  return 0;
}

