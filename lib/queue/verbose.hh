/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

enum VerboseModules {
    all = 0,
    state = 1,
    dag = 2,
    balance = 3,
    drop = 4,
    splitting = 5
};

bool verbose_enabled(VerboseModules module);
