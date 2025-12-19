/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef TRACER_H
#define TRACER_H

class Tracer {
  protected:
    std::ostream *out;
  public:
    Tracer(const char *name);
    Tracer(uint8_t *buff, int buffsize);
    virtual ~Tracer();

    virtual void TaskCreate(int pid, const char *name, uint64_t time) = 0;
    virtual void TaskDispatch(int pid, int cpu, uint64_t time) = 0;
    virtual void TaskPreempt(int pid, uint64_t time) = 0;
    virtual void JobStart(int pid, uint64_t time) = 0;
    virtual void JobFinish(int pid, uint64_t time) = 0;
};
#endif
