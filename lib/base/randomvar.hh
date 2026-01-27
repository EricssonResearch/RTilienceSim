/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef RANDOMVAR_H
#define RANDOMVAR_H

class RandomVar: public ClonableObject {
  private:
    static bool internal_rnd;
  protected:
    double internal_rand(void);
  public:
    virtual sim_time sample(void) {return 0;};
    virtual ~RandomVar() {};
    virtual void dump(char *buff);
    virtual sim_time getMax(void) {return 0;};
    virtual sim_time getMin(void) {return 0;};
    virtual sim_time percentile(double) {return -1;};
    virtual double percentile_prob(double) {return -1;};
    virtual ClonableObject *clone(ObjectCache *);
    virtual double draw(void) {return internal_rand();};
    static void use_internal(void) {internal_rnd = true;};
    static void srand(int s);
    static int grand(void);
};

class Delta: public RandomVar {
  private:
    sim_time val;
  public:
    Delta(sim_time v) {val = v;};
    virtual sim_time sample(void) {return val;}
    virtual void dump(char *buff);

    virtual sim_time getMax(void) {return val;};
    virtual sim_time getMin(void) {return val;};
    virtual ClonableObject *clone(ObjectCache *) {
      return new Delta(val);
    }
};

#endif	/* RANDOMVAR_H */

