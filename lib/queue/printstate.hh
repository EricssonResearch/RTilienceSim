/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __PRINTSTATE_HH__
#define __PRINTSTATE_HH__

#include <iostream>
#include <iomanip>

void print_state(std::string name, sim_time time, int state_id, int flow_id, int pkt_id, int result1=-888, int result2=-888, int result3=-888);

#endif
