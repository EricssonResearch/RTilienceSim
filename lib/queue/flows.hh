/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <map>

class FLOW {
    static std::map<unsigned int, unsigned int> flow_deadlines;
    FLOW() {};
  public:
    static void flow_add(unsigned int id, unsigned int deadline) {
      flow_deadlines[id] = deadline;
    }
    static unsigned int deadline_get(unsigned int id) {
      std::map<unsigned int, unsigned int>::iterator i = flow_deadlines.find(id);

      if (i == flow_deadlines.end()) return 0;
      return i->second;
    }
};
