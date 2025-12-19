/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class WaitObject : virtual public StatObject {
  private:
    sim_time start_time;
  public:
    WaitObject(void) {start_time = -1;};
    int start(sim_time t);
    sim_time end(sim_time t);
};

