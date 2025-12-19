/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef FILEVAR_H
#define FILEVAR_H

class FileVar: public RandomVar {
  private:
    int    *val;
    double *prob;
    unsigned int n;
    bool continuous;
  public:
    FileVar(const double *v, unsigned int size, bool c = true);
    FileVar(double v);
    ~FileVar();
    virtual sim_time percentile(double p);
    virtual double percentile_prob(double p);
    FileVar(const char *filename, bool c = true);
    virtual sim_time sample(void);
    virtual void dump(char *buff);
    virtual sim_time getMax(void) {return n;}
    virtual ClonableObject *clone(ObjectCache *c);
};

#endif	/* FILEVAR_H */
