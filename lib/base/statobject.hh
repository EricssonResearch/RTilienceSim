/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class StatObject {
  protected:
    virtual void submit(sim_time val) = 0;
  public:
    virtual ~StatObject() {};
};
