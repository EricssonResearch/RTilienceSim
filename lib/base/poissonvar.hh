/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef POISSONVAR_H
#define POISSONVAR_H

class PoissonVar: public RandomVar {
  private:
    sim_time mean;
    long long int fact(unsigned int n);
  public:
    PoissonVar(sim_time rt);
    virtual sim_time sample(void);
    virtual void dump(char *buff);
};

#endif	/* POISSONVAR_H */
