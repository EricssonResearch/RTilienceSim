/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cstring>

extern "C" {
#include "dag.h"
#include "dag_io.h"
}

#include "dag_validation.hh"

static bool empty_pmf(const double *pmf)
{
  unsigned int i;

  for (i = 0; i < PMF_SIZE; i++) {
    if (pmf[i] > 0) {
      return false;
    }
  }

  return true;
}

bool validate_dag_config(const struct dag *d, unsigned int state_type, unsigned int conf_get_delay, 
                         unsigned int conf_set_delay, bool multiserver, bool state_fail)
{
    bool found_issues = false;
    for (unsigned int i = 0; i < d->n_nodes; i++) {
        const struct node *n = &d->nodes[i];
        
        // State-related validations
        bool has_node_state = (n->state_type == STATE_TYPE_DISTRIBUTED || n->state_type == STATE_TYPE_REMOTE);
        bool has_global_state = (state_type == STATE_TYPE_DISTRIBUTED || state_type == STATE_TYPE_REMOTE);
        bool has_any_state = has_node_state || has_global_state;
        bool effective_state = has_node_state ? has_node_state : has_global_state;
        // Check if node is a source (no inputs)
        bool is_source = (node_inputs(d, i) == 0);

        // Check state type without delays
        if (effective_state && empty_pmf(n->state_get_time_pmf) && empty_pmf(n->state_set_time_pmf) &&
            conf_get_delay == 0 && conf_set_delay == 0) {
            fprintf(stderr, "WARNING: node %s has state type but no get/set delays specified\n", n->name);
            found_issues = true;
        }
        
        // Check state delays without state type
        if ((!empty_pmf(n->state_get_time_pmf) || !empty_pmf(n->state_set_time_pmf)) && !has_any_state) {
            fprintf(stderr, "ERROR: node %s has state delays but no state type\n", n->name);
            found_issues = true;
        }
        
        // Check cache settings without remote state
        bool effective_remote = (n->state_type == STATE_TYPE_REMOTE) || 
                                (!has_node_state && state_type == STATE_TYPE_REMOTE);
        if (n->state_cached > 0 && !effective_remote) {
            fprintf(stderr, "ERROR: node %s has state_cached but no remote state type\n", n->name);
            found_issues = true;
        }
        if ((!empty_pmf(n->state_get_cache_time_pmf) || n->state_ttl > 0 ||
             n->state_miss_rate > 0 || n->state_warmed || n->state_write_through || n->state_read_through) && 
            (n->state_cached == 0 || !effective_remote)) {
            fprintf(stderr, "ERROR: node %s has cache parameters but state_cached or remote state not set\n", n->name);
            found_issues = true;
        }
        
        // Check state fail without state
        if (n->state_fail_state < 2 && !has_any_state) {
            fprintf(stderr, "WARNING: node %s has fail_state but no state type\n", n->name);
            found_issues = true;
        }
        
        // Reliability/Timeout validations
        if (n->type > 0 && n->n_replicas < 2) {
            fprintf(stderr, "ERROR: node %s has reliability type but n_replicas=%u (need >=2)\n", 
                    n->name, n->n_replicas);
            found_issues = true;
        }
        
        if (n->type == TASK_CRITICAL && (n->tout > 0 || n->dline > 0)) {
            fprintf(stderr, "ERROR: critical node %s has timeout=%u or deadline=%u\n", 
                    n->name, n->tout, n->dline);
            found_issues = true;
        }
        
        if (n->type == TIMEOUT && n->dline > 0) {
            fprintf(stderr, "ERROR: timeout node %s has partial deadline=%u\n", n->name, n->dline);
            found_issues = true;
        }
        
        if (n->type == CPERCENT && (n->tout == 0 || n->tout > 100)) {
            fprintf(stderr, "ERROR: c_percent node %s has invalid tout=%u (must be 1-100)\n", 
                    n->name, n->tout);
            found_issues = true;
        }
        if (n->type == CPERCENT && n->dline > 0) {
            fprintf(stderr, "ERROR: c_percent node %s has partial deadline=%u\n", n->name, n->dline);
            found_issues = true;
        }
        
        if (n->type == PARTIAL_DL && n->tout > 0) {
            fprintf(stderr, "ERROR: partial_dl node %s has timeout=%u\n", n->name, n->tout);
            found_issues = true;
        }
        if (n->type == PARTIAL_DL && (n->dline == 0 || d->deadline == 0)) {
            fprintf(stderr, "ERROR: partial_dl node %s needs pdl=%u and DAG deadline=%u\n", 
                    n->name, n->dline, d->deadline);
            found_issues = true;
        }
        
        if (n->type == DYNAMIC && (d->deadline == 0 || n->tout > 0 || n->dline > 0)) {
            fprintf(stderr, "ERROR: dynamic node %s needs DAG deadline=%u, no tout/pdl\n", 
                    n->name, d->deadline);
            found_issues = true;
        }
        
        // Load balancing validations
        if (strcmp(n->lb_type, "unset") != 0 && n->n_replicas < 2) {
            fprintf(stderr, "WARNING: node %s has lb_type=%s but n_replicas=%u\n", 
                    n->name, n->lb_type, n->n_replicas);
            found_issues = true;
        }
        
        // Recovery without during failure
        if (n->p_recover_during < 1.0 && n->p_fail_during == 0.0) {
            fprintf(stderr, "WARNING: node %s has recovery but no failure probabilities\n", n->name);
            found_issues = true;
        }
        
        // Offset type only for sources
        if (n->offset_type != OFFSET_TYPE_UNKNOWN && !is_source) {
            fprintf(stderr, "WARNING: node %s has offset_type but is not a source\n", n->name);
            found_issues = true;
        }
        
        // Source nodes should not have state
        if (is_source && has_any_state) {
            fprintf(stderr, "WARNING: source node %s has state type (sources don't use state)\n", n->name);
            found_issues = true;
        }
        
        // Source nodes should not have failures or recovery
        if (is_source && (n->p_fail_before > 0.0 || n->p_fail_during > 0.0 || n->p_fail_after > 0.0)) {
            fprintf(stderr, "WARNING: source node %s has failure probabilities (sources don't fail)\n", n->name);
            found_issues = true;
        }
        if (is_source && n->p_recover_during < 1.0) {
            fprintf(stderr, "WARNING: source node %s has recovery settings (sources don't fail)\n", n->name);
            found_issues = true;
        }
    }
    
    // Global validations
    if (multiserver) {
        for (unsigned int i = 0; i < d->n_nodes; i++) {
            if (d->nodes[i].type > 0) {
                fprintf(stderr, "WARNING: multiserver mode with reliability type on node %s\n", 
                        d->nodes[i].name);
                found_issues = true;
                break;
            }
        }
    }
    
    if ((conf_get_delay > 0 || conf_set_delay > 0) && state_type == 0) {
        fprintf(stderr, "WARNING: global state delays set but no -T state type\n");
        found_issues = true;
    }
    
    if (state_fail && state_type == 0) {
        bool any_node_state = false;
        for (unsigned int i = 0; i < d->n_nodes; i++) {
            if (d->nodes[i].state_type != 0) {
                any_node_state = true;
                break;
            }
        }
        if (!any_node_state) {
            fprintf(stderr, "WARNING: -F state_fail enabled but no state configuration\n");
            found_issues = true;
        }
    }
    
    return !found_issues;
}
