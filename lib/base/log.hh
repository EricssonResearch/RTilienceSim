/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef LOG_H
#define LOG_H
#include <iostream>
#include <fstream>

class Log: virtual public StatObject {
    std::ofstream logfile;
  protected:
    virtual void submit(sim_time val);
  public:
    Log(const char *fname): logfile(fname) {
    }
    virtual ~Log() {}
};

#endif /* LOG_H */

