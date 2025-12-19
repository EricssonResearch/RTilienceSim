/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef EXPONENTIALVAR_H
#define EXPONENTIALVAR_H

class ExponentialVar: public RandomVar {
  private:
    double rate;
    double scale;
  public:
    ExponentialVar(double rt, double sc = 10000);
    virtual sim_time sample(void);
    virtual void dump(char *buff);

    virtual ClonableObject *clone(ObjectCache *c);
};

#endif	/* EXPONENITALVAR_H */
