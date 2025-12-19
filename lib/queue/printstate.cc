/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <iomanip>
#include "printstate.hh"
#include "verbose.hh"

void print_state(std::string name, sim_time time, int state_id, int flow_id, int pkt_id, int result1, int result2, int result3) {
    if (!verbose_enabled(VerboseModules::state)) return;
    std::cout << std::left << std::setfill(' ')
    << std::setw(8)  << time
    << std::setw(14) << name;
    if (state_id < 0) std::cout << std::setw(3)  << "-"; else std::cout << std::setw(3)  << state_id;
    std::cout << std::setw(3)  << flow_id
    << std::setw(8)  << pkt_id;
    if (result1 != -888) std::cout << std::setw(8)  << result1; else std::cout << std::setw(8)  << "";
    if (result2 != -888) std::cout << std::setw(8)  << result2; else std::cout << std::setw(8)  << "";
    if (result3 != -888) std::cout << std::setw(8)  << result3; else std::cout << std::setw(8)  << "";
    // Make it easier to track each flow
    // make a lane for each flow 16 characters wide (hoping less than 16 instances in total since id is global, but instances next to each other are same task)
    for (int i=0; i < flow_id; i++) {
        std::cout << std::setw(16) << std::right << "|";
    }
    // print the last digit in packet id after state_id dots
    std::cout << std::right << std::setfill('.') << std::setw(state_id + 1);
    if (state_id < 0)
        std::cout << "\033[32m" << (pkt_id % 10) << "\033[0m";
    else
        std::cout << (pkt_id % 10);
    std::cout << std::endl;
}
