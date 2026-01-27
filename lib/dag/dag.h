/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#define PMF_SIZE 1024

#define TASK_CRITICAL 1
#define TIMEOUT       2
#define PARTIAL_DL    3
#define CPERCENT      4
#define DYNAMIC       5

#define STATE_TYPE_NONE         0
#define STATE_TYPE_DISTRIBUTED  1
#define STATE_TYPE_REMOTE       2

#define OFFSET_TYPE_UNKNOWN     0
#define OFFSET_TYPE_ZERO        1
#define OFFSET_TYPE_UNIFORM     2
#define OFFSET_TYPE_UNIPROB     3

struct node {
  char name[32];
  double c_pmf[PMF_SIZE];
  double p_fail_before;
  double p_fail_during;
  double p_fail_after;
  double p_recover_during;
  double recover_pmf[PMF_SIZE];
  unsigned int queues_len;
  unsigned int resend_queues_len;
  unsigned int n_replicas;
  int offset_type;
  unsigned int tout;
  unsigned int dline;
  const char *lb_type;
  unsigned char type;
  unsigned int state_type;
  double state_get_time_pmf[PMF_SIZE];
  double state_set_time_pmf[PMF_SIZE];
  double forward_time_pmf[PMF_SIZE];
  int forward_time_pmf_present;
  unsigned int state_cached;
  double state_get_cache_time_pmf[PMF_SIZE];
  double state_set_local_time_pmf[PMF_SIZE];
  unsigned int state_ttl;
  unsigned int state_miss_rate;
  bool state_warmed;
  bool state_write_through;
  bool state_read_through;
  unsigned int state_fail_state;  // 0 = false, 1 = true, 2 = unset
};

struct dag {
  struct node *nodes;
  bool *m;
  unsigned int n_nodes;
  unsigned int n;
  unsigned int deadline;
};
