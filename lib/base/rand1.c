/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "sim_rand.h"

#define N 2147483647
#define D 16807

#define R (N % D)
#define Q (N / D)

static int n = 1;

double gen_rand(void)
{
  int q, r;

  q = n / Q;
  r = n % Q;

  n = D * r - R * q;
  if (n < 0) n += N;

  return (double)n / (double)N;
}

void seed_rand(int s)
{
  n = s;
}

int get_seed(void)
{
  return n;
}
