/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __DAG_VALIDATION_HH__
#define __DAG_VALIDATION_HH__

struct dag;

bool validate_dag_config(const struct dag *d, unsigned int state_type, unsigned int conf_get_delay, 
                         unsigned int conf_set_delay, bool multiserver, bool state_fail);

#endif