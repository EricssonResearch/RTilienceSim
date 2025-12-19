/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class ValObject : virtual public StatObject {
  public:
    void insert(sim_time val) {submit(val);}
};


