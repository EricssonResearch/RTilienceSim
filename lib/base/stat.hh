/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef STAT_H
#define STAT_H

class Stat : virtual public StatObject {
  private:
    sim_time avg;
    sim_time min;
    sim_time max;
    sim_time m2;
    long long int n;
  protected:
    virtual void submit(sim_time val);
  public:
    Stat(void);
    sim_time getMax(void) const;
    sim_time getMin(void) const;
    sim_time getAverage(void) const;
    sim_time getVariance(void) const;
    long long int getNum(void) const;
    sim_time getConfidence(int conf) const;
};

#endif /* STAT_H */
