/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstring>

#include "clonableobject.hh"
#include "randomvar.hh"
#include "filevar.hh"

#define SIZE_CHUNK 100

FileVar::FileVar(const double *v, unsigned int size, bool c) : continuous(c)
{
  double sum = 0;

  if (size > 0) {
    val  = (int    *)malloc(sizeof(int) * size);
    prob = (double *)malloc(sizeof(double) * size);

    for (n = 0; n < size; n++) {
      sum    += v[n];
      if (1.0 - sum < 0.0000001) sum = 1.0;
      val[n]  = n;
      prob[n] = sum;
    }
  } else {
    val  = nullptr;
    prob = nullptr;
    n    = 0;
  }
}

FileVar::FileVar(double v): continuous(false)
{
  // Geometric
  double prod = v;
  double sum = v;
  unsigned int L=256;

  val  = (int    *)malloc(sizeof(int)    * L);
  prob = (double *)malloc(sizeof(double) * L);

  val[0] = 1;
  prob[0] = v;
  n=1;
  while(sum < 1.0) {
    for (; n < L; n++) {
      prod *= (1.0 - v);
      sum += prod;
      if (1.0 - sum < 0.0001) {
        sum = 1.0;
        break;
      }
      val[n]  = n + 1;
      prob[n] = sum;
    }
    if (sum < 1.0) {
      L += 256;
      val  = (int    *)realloc(val, sizeof(int)     * L);
      prob = (double *)realloc(prob, sizeof(double) * L);
    }
  }
  for( ; n < L; n++) {
    val[n]  = n + 1;
    prob[n] = 1.0;
  }
}

FileVar::~FileVar()
{
  free(val);
  free(prob);
}

FileVar::FileVar(const char *filename, bool c): continuous(c)
{
  std::ifstream in(filename);
  unsigned int size;

  size = SIZE_CHUNK;
  val  = (int    *)malloc(sizeof(int)    * size);
  prob = (double *)malloc(sizeof(double) * size);
  n = 0;
  while(in >> val[n] >> prob[n]) {
    n++;
    if (n == size) {
      size += SIZE_CHUNK;
      val  = (int    *)realloc(val, sizeof(int)     * size);
      prob = (double *)realloc(prob, sizeof(double) * size);
    }
  }
}

sim_time FileVar::sample(void)
{	
  double r = internal_rand();
  int i = 0;
  sim_time res;

  if(n == 0 || prob[n - 1] < 1.0) {
std::cout << "N: " << n << " p: " << prob[n - 1] << "   " << 1.0 - prob[n - 1] << std::endl;
    return -1;
  }

  while(r > prob[i]) {
    i++;
  }

  res = val[i];
  if (continuous && i > 0 && prob[i - 1] > 0.0) {
    res -= (sim_time)((prob[i] - r) / (prob[i] - prob[i - 1])) * (val[i] - val[i - 1]);
  }

  return res;
}

void FileVar::dump(char *buff)
{
  std::stringstream out;

  out.rdbuf()->pubsetbuf(buff, 32/*FIXME!*/);
  out << "FileVar";
}

sim_time FileVar::percentile(double p)
{
  unsigned int i = 0;
   
  while (prob[i] < p) {
    i++;
  }
  return i;
}

double FileVar::percentile_prob(double p)
{
  unsigned int i = 0;
  while (prob[i] < p) {
    i++;
  }
  double res = val[i];

  if (i > 0) {
    res -= (double)((prob[i] - p) / (prob[i] - prob[i - 1])) * (val[i] - val[i - 1]);
  }
  return res;
}

ClonableObject *FileVar::clone(ObjectCache *cache)
{
  FileVar *res = new FileVar(nullptr, 0, continuous);

  cache->insert(this, res);
  res->n = n;
  res->val  = (int    *)malloc(sizeof(int)    * n);
  res->prob = (double *)malloc(sizeof(double) * n);
  memcpy(res->val,  val,  sizeof(int)    * n);
  memcpy(res->prob, prob, sizeof(double) * n);

  return res;
}
