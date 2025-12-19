/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "detvar.hh"

#define SIZE_CHUNK 100

DetVar::DetVar(const char *filename)
{
  std::ifstream in(filename);
  int size;

  size = SIZE_CHUNK;
  values = (sim_time *)malloc(sizeof(sim_time) * size);
  n = 0;
  pos = 0;
  while(in >> values[n])
  {
    n++;
    if (n == size) {
      size += SIZE_CHUNK;
      values = (sim_time *)realloc(values, sizeof(sim_time) * size);
    }
  }
}

sim_time DetVar::sample(void)
{
  if(n == 0 || pos == n) {
    return -1;
  }
	
  return values[pos++];
}

void DetVar::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "DetVar";
}
