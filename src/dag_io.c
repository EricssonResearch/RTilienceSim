/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <limits.h>
#include <assert.h>
#include <graphviz/cgraph.h>

#include "dag.h"
#include "dag_io.h"


static int find_node(const struct dag *d, const char *name)
{
  unsigned int i;

  for (i = 0; i < d->n_nodes; i++) {
    if (!strcmp(d->nodes[i].name, name)) {
      return i;
    }
  }

  return -1;
}

static int pmf_read_1(double *pmf, const char *s)
{
  char p[16];
  unsigned int i   = 0;
  unsigned int cnt = 0;
  double sum = 0;

  //printf("PMF: %s\n", s);
  while (*s) {
    if (*s == ',' || *s == ']') {
      if (cnt >= PMF_SIZE) {
        fprintf(stderr,"ERROR: pmf too big!\n");
        exit(EXIT_FAILURE);
      }
      p[i] = 0;
      i = 0;
      pmf[cnt++] = atof(p);
      sum+=atof(p);
    } else if ((*s >= '0' && *s <= '9') || *s == '.') {
      p[i++] = *s;
    }
    s++;
  }
  if (sum != 1.0) {
    fprintf(stderr,"ERROR: pmf must sum to 1!\n");
  }
  return cnt;
}

static int pmf_read_2(double *pmf, const char *s)
{
  char p[16];
  unsigned int i   = 0;
  unsigned int cnt = 0, val = 0;;
  double sum = 0;

  while (*s) {
    if (*s == ',' || *s == '}') {
      if (val >= PMF_SIZE) {
        fprintf(stderr,"ERROR: pmf too big!\n");
        exit(EXIT_FAILURE);
      }
      p[i] = 0;
      i = 0;
      assert(pmf[val] == 0.0);
      pmf[val] = atof(p);
      sum+=atof(p);
      if (val > cnt) {
        cnt = val;
      }
    } else if (*s == ':') {
      p[i] = 0;
      i = 0;
      val = atoi(p);
    } else if ((*s >= '0' && *s <= '9') || *s == '.') {
      p[i++] = *s;
    }
    s++;
  }
  return cnt;
}

static int pmf_read(double *pmf, const char *s)
{
  if (*s == '[') {
    return pmf_read_1(pmf, s + 1);
  } else if (*s == '{') {
    return pmf_read_2(pmf, s + 1);
  }

  return -1;
}

static unsigned int m_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "M");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res > 0 && res < 8192) {		/* FIXME: 8192 is considered as M_max */
      return res;
    }
  }

  return 1;
}

static int offset_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "offset");
  if (m && *m) {
    if (!strcmp(m, "zero"))  return OFFSET_TYPE_ZERO;
    if (!strcmp(m, "uniform"))   return OFFSET_TYPE_UNIFORM;
    if (!strcmp(m, "uniprob"))   return OFFSET_TYPE_UNIPROB;
  }

  return OFFSET_TYPE_UNKNOWN;
}

static unsigned int tout_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "tout");
  if (m) {
    unsigned int res;

    res = atoi(m);
    return res;
  }

  return 0;
}

static unsigned int dline_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "pdl");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res > 0 && res < 10000) {		/* FIXME: 10000 is considered as partial_dl_max */
      return res;
    }
  }

  return 0;
}

static unsigned int type_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "t");
  if (m && *m) {
    if (!strcmp(m, "critical"))  return TASK_CRITICAL;
    if (!strcmp(m, "timeout"))   return TIMEOUT;
    if (!strcmp(m, "pdeadline")) return PARTIAL_DL;
    if (!strcmp(m, "c_percent")) return CPERCENT;
    if (!strcmp(m, "dynamic"))   return DYNAMIC;

    return -1;
  }

  return 0;
}

static const char * lb_type_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "lb_type");
  if (m && *m) {
    if (!strcmp(m, "rr")) return "rr";
    if (!strcmp(m, "sticky")) return "sticky";
    if (!strcmp(m, "semisticky")) return "semisticky";
  }

  return "unset";
}


static double pfail_before_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "pfail_before");
  if (m) {
    double res;

    res = atof(m);
    if (res > 0.0 && res <= 1.0) {
      return res;
    }
  }

  return 0;
}

static double pfail_during_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "pfail_during");
  if (m) {
    double res;

    res = atof(m);
    if (res > 0.0 && res <= 1.0) {
      return res;
    }
  }

  return 0;
}

static double pfail_after_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "pfail_after");
  if (m) {
    double res;

    res = atof(m);
    if (res > 0.0 && res <= 1.0) {
      return res;
    }
  }

  return 0;
}


static double precover_during_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "precover");
  if (m) {
    double res;

    res = atof(m);
    if (res > 0.0 && res <= 1.0) {
      return res;
    }
  }

  return 1.0;
}

static unsigned int qlen_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "qlen");
  if (m && *m) {
    unsigned int res;

    res = atoi(m);
    return res;
  }

  return UINT32_MAX;
}

static unsigned int resend_qlen_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "resend_qlen");
  if (m && *m) {
    unsigned int res;

    res = atoi(m);
    return res;
  }

  return UINT32_MAX;
}

static int state_type_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_type");
  if (m && *m) {
    if (!strcmp(m, "distributed"))  return STATE_TYPE_DISTRIBUTED;
    if (!strcmp(m, "remote"))   return STATE_TYPE_REMOTE;
  }

  return 0;
}

static unsigned int state_get_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_get");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_set_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_set");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_cached(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_cached");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_ttl_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_ttl");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_missratio_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_missratio");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_get_cache_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_get_cache");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_set_cache_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_set_cache");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res >= 0) {
      return res;
    }
  }

  return 0;
}

static unsigned int state_writethrough_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_writethrough");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res == 1) {
      return true;
    }
  }

  return false;
}

static unsigned int state_readthrough_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_readthrough");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res == 1) {
      return true;
    }
  }

  return false;
}

static bool state_warmed_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "state_warmed");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res == 1) {
      return true;
    }
  }

  return false;
}

static unsigned int deadline_read(Agraph_t *d)
{
  const char *m;

  m = agget(d, "deadline");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res > 0 && res < 10000) {		/* FIXME: 10000 is considered as maximum deadline */
      return res;
    }
  }

  return 0;
}

static unsigned int fail_state_read(Agnode_t *n)
{
  const char *m;

  m = agget(n, "fail_state");
  if (m) {
    unsigned int res;

    res = atoi(m);
    if (res == 1) {
      return 1;
    } else if (res == 0) {
      return 0;
    }
  }

  return 2;  // unset
}

static int recover_pmf_read(double *pmf, Agnode_t *n)
{
  const char *m;

  m = agget(n, "pmf_recover");
  if (m) {
    return pmf_read(pmf, m);
  }

  return -1;
}

struct dag *dag_read(const char *fname)
{
  Agraph_t *g;
  Agnode_t *n;
  unsigned int cnt, i, j;
  struct dag *res;
  unsigned int n_nodes;
  FILE *f;

  f = fopen(fname, "r");
  if (f == NULL) {
    fprintf(stderr, "ERROR: cannot open %s\n", fname);
    exit(EXIT_FAILURE);
  }

  g = agread(f, 0);
  if (g == NULL) {
    return NULL;
  }
  n_nodes = agnnodes(g);
  res = malloc(sizeof(struct dag) + sizeof(struct node) * n_nodes + sizeof(bool) * n_nodes * n_nodes);
  if (res == NULL) {
    agclose(g);

    return NULL;
  }
  memset(res, 0, sizeof(struct dag) + sizeof(struct node) * n_nodes + sizeof(bool) * n_nodes * n_nodes);
  res->n_nodes = n_nodes;
  res->nodes   = (struct node *)(res + 1);
  res->m       = (bool *)(res->nodes + res->n_nodes);
  for (i = 0; i < res->n_nodes; i++) {
    for (j = 0; j < res->n_nodes; j++) {
      res->m[i + res->n_nodes * j] = false;
    }
  }
  res->n = 0;
  res->deadline = deadline_read(g);

  cnt = 0;
  n = agfstnode(g);
  while (n) {
    int recover_len;

    strcpy(res->nodes[cnt].name, agnameof(n));
    pmf_read(res->nodes[cnt].c_pmf, agget(n, "c"));
    res->nodes[cnt].type = type_read(n);
    res->nodes[cnt].n_replicas = m_read(n);
    res->nodes[cnt].offset_type = offset_read(n);
    res->nodes[cnt].tout  = tout_read(n);
    res->nodes[cnt].dline = dline_read(n);
    res->nodes[cnt].lb_type = lb_type_read(n);
    res->nodes[cnt].p_fail_before = pfail_before_read(n);
    res->nodes[cnt].p_fail_during = pfail_during_read(n);
    res->nodes[cnt].p_fail_after = pfail_after_read(n);
    res->nodes[cnt].p_recover_during = precover_during_read(n);
    recover_len = recover_pmf_read(res->nodes[cnt].recover_pmf, n);
    if (recover_len > 0) {
      // Flag a recover PMF by setting p_recover negative
      res->nodes[cnt].p_recover_during = (double) -recover_len;
    }
    res->nodes[cnt].queues_len = qlen_read(n);
    res->nodes[cnt].resend_queues_len = resend_qlen_read(n);
    res->nodes[cnt].state_type = state_type_read(n);
    res->nodes[cnt].state_get_time = state_get_read(n);
    res->nodes[cnt].state_set_time = state_set_read(n);
    res->nodes[cnt].state_cached = state_cached(n);
    res->nodes[cnt].state_get_cache_time = state_get_cache_read(n);
    res->nodes[cnt].state_set_cache_time = state_set_cache_read(n);
    res->nodes[cnt].state_get_time = state_get_read(n);
    res->nodes[cnt].state_ttl = state_ttl_read(n);
    res->nodes[cnt].state_miss_rate = state_missratio_read(n);
    res->nodes[cnt].state_warmed = state_warmed_read(n);
    res->nodes[cnt].state_write_through = state_writethrough_read(n);
    res->nodes[cnt].state_read_through = state_readthrough_read(n);
    res->nodes[cnt].state_fail_state = fail_state_read(n);

    
    if (res->nodes[cnt].type == TASK_CRITICAL) {
      if (res->nodes[cnt].tout || res->nodes[cnt].dline) {
        fprintf(stderr, "ERROR: critical node with deadline or timeout?\n");
        agclose(g);

        return NULL;
      }
    } else if (res->nodes[cnt].type == TIMEOUT) {
      if (/*!res->nodes[cnt].tout ||*/ res->nodes[cnt].dline) {
        fprintf(stderr, "ERROR: timeout = 0 or deadline with timeout?\n");
        agclose(g);

        return NULL;
      }
    } else if (res->nodes[cnt].type == CPERCENT) {
      if (!res->nodes[cnt].tout || res->nodes[cnt].tout > 100 || res->nodes[cnt].dline) {
        fprintf(stderr, "ERROR: wrong c percentage or partial deadline with timeout?\n");
        agclose(g);

        return NULL;
      }
    } else if (res->nodes[cnt].type == PARTIAL_DL) {
      if (res->nodes[cnt].tout || !res->nodes[cnt].dline) {
        fprintf(stderr, "ERROR: deadline = 0 or timeout with partial deadline?\n");
        agclose(g);

        return NULL;
      }
    } else if (res->nodes[cnt].type == DYNAMIC) {
      if (!res->deadline || res->nodes[cnt].tout || res->nodes[cnt].dline ) {
        fprintf(stderr, "ERROR: dynamic mode mush have e2e deadline and can't have timeout nor partial deadline!\n");
        agclose(g);

        return NULL;
      }  
    } else if (res->nodes[cnt].type) {
      fprintf(stderr, "ERROR: unknown node type?\n");
      agclose(g);

      return NULL;
    }
    n = agnxtnode(g,n);
    cnt++;
  }

  cnt = 0;
  n = agfstnode(g);
  while (n) {
    Agedge_t    *e;

    e = agfstout(g, n);
    /* TODO: Add some checks! */
    while (e) {
      int out = find_node(res, agnameof(aghead(e)));

      if (out < 0) {
        free(res);

	return NULL;
      }
      res->m[cnt + res->n_nodes * out] = true;
      e = agnxtout(g, e);
    }
    n = agnxtnode(g,n);
    cnt++;
  }

  agclose(g);

  return res;
}

unsigned int node_outputs(const struct dag *d, unsigned int i)
{
  unsigned int j, cnt = 0;

  for (j = 0; j < d->n_nodes; j++) {
    if (d->m[i + d->n_nodes * j]) {
      cnt++;
    }
  }

  return cnt;
}

int node_output(const struct dag *d, unsigned int i, unsigned int n)
{
  unsigned int j, cnt = 0;

  for (j = 0; j < d->n_nodes; j++) {
    if (d->m[i + d->n_nodes * j]) {
      if (cnt == n) return j;
      cnt++;
    }
  }

  return -1;
}

unsigned int node_inputs(const struct dag *d, unsigned int i)
{
  unsigned int j, cnt = 0;

  for (j = 0; j < d->n_nodes; j++) {
    if (d->m[j + d->n_nodes * i]) {
      cnt++;
    }
  }

  return cnt;
}

int node_input(const struct dag *d, unsigned int i, unsigned int n)
{
  unsigned int j, cnt = 0;

  for (j = 0; j < d->n_nodes; j++) {
    if (d->m[j + d->n_nodes * i]) {
      if (cnt == n) return j;
      cnt++;
    }
  }

  return -1;
}

bool is_sink(const struct dag *d, unsigned int i)
{
  return node_outputs(d, i) == 0;
}

void dag_display(struct dag *d)
{
  unsigned int i;

  printf("#DAG deadline: %u\n", d->deadline);
  for (i = 0; i < d->n_nodes; i++) {
    unsigned int j;

    printf("#%s (%u outputs, %u inputs)\n#\tOutputs:", d->nodes[i].name, node_outputs(d, i), node_inputs(d, i));
#if 0
    for (j = 0; j < d->n_nodes; j++) {
      if (d->m[i + d->n_nodes * j]) {
        printf("%s ", d->nodes[j].name);
      }
    }
#else
    j = 0;
    while(node_output(d, i, j) >= 0) {
      printf("%s ", d->nodes[node_output(d, i, j++)].name);
    }
#endif
    printf("\n");
  }
}

void dag_release(struct dag *d)
{
  free(d);
}

