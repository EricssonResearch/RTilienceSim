/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

// #include "splittingstructs.hh"

void splitting_DPR(StateSplitting *state, bool autotune = false);

void DPR_reordering(StateSplitting *state);

SplittingAutotuneStatistics* DPR_autotune_iterative(StateSplitting *state);

SplittingAutotuneStatistics* DPR_autotune_iterative_geometric(StateSplitting *state);