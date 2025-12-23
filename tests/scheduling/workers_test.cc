/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>

#include "workers.hh"

int main(int argc, char *argv[])
{
  Workers w;
  int res;

  res = w.parse(argv[1]);
  if (res < 0) {
    std::cerr << "Parse failed!" << std::endl;

    return -1;
  }

  w.display();

  return 0;
}
