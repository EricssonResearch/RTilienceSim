/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

struct StateSplitting {
  unsigned int current_lvl;
  unsigned int termination_lvl;
  std::vector<Queue *> q;
  EventList *elp;
  SinkSplitting *sink;
  std::vector<Split *> splits;
  std::vector<StateSync *> statesyncs;
  std::vector<Source *> sources;
  std::vector<Join *> joins;
  std::vector<std::vector<unsigned int>> paths;
};

StateSplitting *state_clone(StateSplitting *s);

void state_delete(StateSplitting *s);
