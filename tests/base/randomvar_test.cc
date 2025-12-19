/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <cstdlib>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "filevar.hh"

int main(int argc, char *argv[])
{
  RandomVar *v;
  unsigned int n_samples = 1000;
  unsigned int i;

  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <CDF file name>" << std::endl;

    return -1;
  }
  v = new FileVar(argv[1]);
  for (i = 0; i < n_samples; i++) {
    std::cout << v->sample() << std::endl;
  }

  return 0;
}
