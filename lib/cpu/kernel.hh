/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __KERNEL_H__
#define __KERNEL_H__

class SchedulableEntity;

class Kernel {
  public:
    virtual void unblock(SchedulableEntity *task, long long int t) = 0;
    virtual void block(SchedulableEntity *task, long long int t) = 0;
    virtual void terminate(SchedulableEntity *) {};
    virtual ~Kernel(void) {};
};

#endif	/* __KERNEL_H__ */
