/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "parse_int.h"

int main(int argc, char *argv[])
{
  if (argc < 2) {
    std::cerr << "Gimme a string!" << std::endl;

    return -1;
  }

  std::cout << "'" << argv[1] << "' = " << parse_uint(argv[1]) << std::endl;

  return 0;
}
