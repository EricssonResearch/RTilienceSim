/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef DETVAR_H
#define DETVAR_H

class DetVar: public RandomVar {
  private:
    sim_time *values;
    int n;
    int pos;
  public:
    DetVar(const char *filename);
    virtual sim_time sample(void);
    virtual void dump(char *buff);
};

#endif	/* DETVAR_H */
