/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef UNIFORMVAR_H
#define UNIFORMVAR_H

class UniformVar: public RandomVar {
  private:
    int lowerbound;
    int upperbound;
  public:
    UniformVar(int lowerbound, int upperbound);
    virtual sim_time sample(void);
    virtual void dump(char *buff);

    virtual sim_time getMax(void) {return upperbound;};
    virtual sim_time getMin(void) {return lowerbound;};

    virtual ClonableObject *clone(ObjectCache *cache);
};

#endif	/* UNIFORMVAR_H */
