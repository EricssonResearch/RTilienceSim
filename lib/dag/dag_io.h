/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

struct dag *dag_read(const char *fname);
void dag_release(struct dag *d);
void dag_display(struct dag *d);
unsigned int node_outputs(const struct dag *d, unsigned int i);
unsigned int node_inputs(const struct dag *d, unsigned int i);
int node_output(const struct dag *d, unsigned int i, unsigned int n);
int node_input(const struct dag *d, unsigned int i, unsigned int n);
bool is_sink(const struct dag *d, unsigned int i);
