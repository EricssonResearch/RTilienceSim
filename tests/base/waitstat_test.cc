/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "statobject.hh"
#include "stat.hh"
#include "waitobject.hh"
#include "waitstat.hh"

int main()
{
  int start[] = {1, 10, 20, 35, -1};
  int end[] = {6, 20, 28, 50, -1};
  int i;
  int res;
  WaitStat ws, ws_e1, ws_e2, ws_e3;

  std::cout << "Testing wait statistics...\n";
  for (i = 0; start[i] > 0; i++) {
    std::cout << "Start " << start[i] << "... ";
    res = ws.start(start[i]);
    if (res < 0) {
      std::cout << res << "!\n";

      return -1;
    }
    std::cout << "ok\t";

    std::cout << "End " << end[i] << "... ";
    res = ws.end(end[i]);
    if (res < 0) {
      std::cout << res << "!\n";

      return -1;
    }
    std::cout << "wait time " << res << ", ok\n";
  }
  std::cout << "Min wait time: "           << ws.getMin()          << std::endl;
  std::cout << "Max wait time: "           << ws.getMax()          << std::endl;
  std::cout << "Avg wait time: "           << ws.getAverage()      << std::endl;
  std::cout << "Variance: "                << ws.getVariance()     << std::endl;
  std::cout << "90% confidence interval: " << ws.getConfidence(90) << std::endl;
  std::cout << "95% confidence interval: " << ws.getConfidence(95) << std::endl;

  std::cout << "\nTesting error conditions...\n";
  std::cout << "Double start... ";
  res = ws_e1.start(1);
  std::cout << res << "... ";
  res = ws_e1.start(1);
  std::cout << res << std::endl;

  std::cout << "No start... ";
  res = ws_e2.end(1);
  std::cout << res << std::endl;

  std::cout << "Wrong end... ";
  res = ws_e3.start(10);
  std::cout << res << "... ";
  res = ws_e3.end(1);
  std::cout << res << std::endl;

  return 0;
}
