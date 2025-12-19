/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class LimitStat : virtual public StatObject
{
  private:
    sim_time *limits;
    unsigned int limits_dim;
    int *limits_hit;
    unsigned int hit_count;
    unsigned int total;
  public:
    LimitStat(sim_time lim);
    LimitStat(sim_time *lims, int dim);
    sim_time *getLimits(void);
    int getLimitsDim(void);
    double *getHitRatio(void);
    double getMissRatio(void);
    int getTotal(void);
    void submit(sim_time val);
};
