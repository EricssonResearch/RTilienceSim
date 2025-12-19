/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef DISTRIBUTION_H
#define DISTRIBUTION_H
#include <map>

class Distribution: virtual public StatObject {
    std::map<sim_time, unsigned long long int> map;
    long long int n;
    unsigned int scale;
    unsigned int base;
  protected:
    virtual void submit(sim_time val);
  public:
    Distribution(void) {n = 0; scale = 1; base = 0;};
    Distribution(unsigned int s) {n = 0; scale = s; base = 0;};
    Distribution(unsigned int s, unsigned int b) {n = 0; scale = s; base = b;};
    virtual ~Distribution();
    double getP(sim_time x);
    template<typename Functor> void process(Functor f, bool reverse = false)
    {
      if (reverse) {
        std::map<sim_time, unsigned long long int>::reverse_iterator i;
        for (i = map.rbegin(); i != map.rend(); i++) {
          f(i->first, i->second, (double)i->second / (double)n);
        }
      } else {
        std::map<sim_time, unsigned long long int>::iterator i;
        for (i = map.begin(); i != map.end(); i++) {
          f(i->first, i->second, (double)i->second / (double)n);
        }
      }
    }
    long long int getN(void) {return n;};
    /*
     * Compute the size of the Dvoretzky–Kiefer–Wolfowitz (DKF)
     * confidence band. See
     * https://en.wikipedia.org/wiki/Dvoretzky%E2%80%93Kiefer%E2%80%93Wolfowitz_inequality
     */
    double getDKW_epsilon(double conf);
//    Distribution& operator=(Distribution other) {
//      map = other.map;
//      n = other.n;
//      scale = other.scale;
//      base = other.base;
//
//      return *this;
//    }
};

#endif /* DISTRIBUTION_H */
