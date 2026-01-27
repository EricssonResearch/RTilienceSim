/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef VERBOSE_HH
#define VERBOSE_HH

enum VerboseModules {
    all = 0,
    state = 1,
    dag = 2,
    balance = 3,
    drop = 4,
    splitting = 5,
    trace = 6
};

bool verbose_enabled(VerboseModules module);

#endif // VERBOSE_HH
