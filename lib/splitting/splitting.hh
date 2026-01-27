/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <unordered_map>

void run_splitting(EventList *eventlist, std::vector<Queue *> q, Sink *sink, std::vector<Split *> splits, std::vector<StateSync *> statesyncs, std::vector<Source *> sources, std::vector<Join *> joins, std::vector<std::vector<unsigned int>> paths);

SplittingConf* read_splitting_config(std::string filename, bool silent = false);
