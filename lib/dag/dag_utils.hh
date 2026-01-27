/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class Link;
extern std::vector<Split *> splits;
extern std::vector<StateSync *> statesyncs;
extern std::vector<Link *> dag_links;
Link *create_link_to(Node_in *target);
Queue *queue_generate(const struct dag *d, unsigned int i, Node_in *out, std::vector<Queue *> q, std::vector<Join *> joins, EventList *l);
Join *join_generate(const struct dag *d, Node_in *next, unsigned int i);
void dag_display(const struct dag *d, std::vector<Queue *> q, sim_time t_max, bool multiserver);
void notifier_start(EventList *l, sim_time p, sim_time t_max, const std::vector<Queue *> &q = {}, const std::vector<Source *> &s = {});
void set_slotted(bool s);
std::vector<std::vector<unsigned int>> find_all_paths(const struct dag *d);
