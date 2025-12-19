/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "statobject.hh"
#include "log.hh"

void Log::submit(sim_time val)
{
  logfile << val << std::endl;
}
