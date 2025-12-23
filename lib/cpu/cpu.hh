/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class CPU {
  private:
    static int cpu_id;
    int cid;
    SchedulableEntity *old_exec;
    WaitObject *idleStat;
  protected:
    SchedulableEntity *current;	// Used by Server
  public:
    CPU(void) {idleStat = NULL; current = NULL; cid = cpu_id++;};
    CPU(WaitObject *s) {idleStat = s; current = NULL; cid = cpu_id++;};
    virtual ~CPU(void) {};
    SchedulableEntity *exec(void) {return current;};
    void prepare_dispatch(SchedulableEntity *task, long long int t);
    void finish_dispatch(long long int t);
    virtual void dispatch_task(SchedulableEntity *task, long long int t);
};
