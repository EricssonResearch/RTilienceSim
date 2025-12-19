/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef DEADLINESTAT_H
#define DEADLINESTAT_H

class Dl : virtual public StatObject
{
  private:
    sim_time deadline;
    int missed_deadline;
    int total;
  protected:
    virtual void submit(sim_time val);
  public:
    Dl(int dl) {
      deadline = dl;
      missed_deadline = 0;
      total = 0;
    };
    sim_time getDeadLine(void);
    int getTotal(void);
    double getMissRatio(void);
};

class DeadlineStat : public Dl, public WaitObject {
  public:
    DeadlineStat(sim_time dl) : Dl(dl) {
    }
};


#endif	/* DEADLINESTAT_H */
