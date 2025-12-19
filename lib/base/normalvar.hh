/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef NORMALVAR_H
#define NORMALVAR_H

class NormalVar: public RandomVar {
  private:
    sim_time mean;
    sim_time stddev;
  public:
    NormalVar(sim_time mean, sim_time stddev);
    virtual sim_time sample(void);
    virtual void dump(char *buff);
};

#endif	/* NORMALVAR_H */
