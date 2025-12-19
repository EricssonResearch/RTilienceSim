/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>

extern "C" {
#include "dag.h"
#include "dag_io.h"
}

#include "flows.hh"

int main(int argc, char *argv[])
{
  (void)argc;
  unsigned int i;
  struct dag *d = dag_read(argv[1]);

  dag_display(d);

  FLOW::flow_add(0, d->deadline);

  for (i = 0; i < 5; i++) {
    std::cout << "Flow " << i << " has deadline " << FLOW::deadline_get(i) << std::endl;
  }

  return 0;
}
