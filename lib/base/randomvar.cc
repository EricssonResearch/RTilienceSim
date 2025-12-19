/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <sstream>
#include <random>
#include <cmath>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "uniformvar.hh"
extern "C" {
#include "sim_rand.h"
}

static int old_rnd;
bool RandomVar::internal_rnd;

void RandomVar::srand(int s)
{
  if (internal_rnd) {
    seed_rand(s);
  } else {
    ::srand(s);
  }
}

int RandomVar::grand(void)
{
  if (internal_rnd) {
    return get_seed();
  } else {
    return old_rnd;
  }
}

double RandomVar::internal_rand(void)
{
  if (internal_rnd) {
    return gen_rand();
  } else {
    old_rnd = rand();
    return ((double) old_rnd / (RAND_MAX));
  }
}

void RandomVar::dump(char *buff) {
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "";
}

ClonableObject *RandomVar::clone(ObjectCache *)
{
  return new RandomVar();
}

void Delta::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << val;
}

