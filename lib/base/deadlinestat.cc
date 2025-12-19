/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "statobject.hh"
#include "waitobject.hh"
#include "deadlinestat.hh"

double Dl::getMissRatio(void)
{	
  return missed_deadline / (double)total;
}

sim_time Dl::getDeadLine(void)
{
  return deadline;
}

int Dl::getTotal(void)
{
  return total;
}

void Dl::submit(sim_time val)
{
  if(val > deadline) {
    missed_deadline++;
  }
	
  total++;
}
