/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef __SIM_RAND__
#define __SIM_RAND__

double gen_rand(void);
void seed_rand(int s);
int get_seed(void);

#define UNIF(c1, c2) (c1 + gen_rand() * (c2 - c1))

#endif /* __SIM_RAND */
