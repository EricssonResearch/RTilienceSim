/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef WAITDISTRIBUTION_H
#define WAITDISTRIBUTION_H

class WaitDistribution: public Distribution, public WaitObject {
  public:
    WaitDistribution(void) {};
    WaitDistribution(unsigned int s): Distribution(s) {};
    WaitDistribution(unsigned int s, unsigned int b): Distribution(s, b) {};
};

#endif /* WAITDISTRIBUTION_H */

