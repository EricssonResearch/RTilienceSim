/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <sstream>
#include <cstdint>

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "periodicevent.hh"
#include "randomvar.hh"
#include "filevar.hh"
#include "sporadicevent.hh"
#include "statobject.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "valdistribution.hh"
#include "packet.hh"
#include "queue.hh"
#include "source.hh"
#include "multiserverqueue.hh"
#include "failingmultiserverqueue.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "failingqueue.hh"
#include "packetqueue.hh"
#include "split.hh"
#include "join.hh"
#include "link.hh"
#include "statefulqueue.hh"
#include "dummystate.hh"
#include "diststate.hh"
#include "synchronizedstate.hh"
#include "remotestate.hh"

extern "C" {
#include "dag.h"
#include "dag_io.h"
}

#include "dag_utils.hh"
#include "verbose.hh"
#include "common.hh"

std::vector<Split *> splits;
std::vector<StateSync *> statesyncs;
std::vector<Link *> dag_links;
static bool slotted = false;
void set_slotted(bool s)
{
  slotted = s;
}

class PeriodicNotifier: public SimObject {
    std::vector<Queue *> queues;
    std::vector<Source *> sources;
    sim_time max;
  public:
    PeriodicNotifier(sim_time t, const std::vector<Queue *> &q, const std::vector<Source *> &s): max(t) {
      // Copy q to queues
      for (auto i = q.begin(); i != q.end(); i++) {
        if (*i) {
          queues.push_back(*i);
        }
      }
      // Copy s to sources
      for (auto i = s.begin(); i != s.end(); i++) {
        if (*i) {
          sources.push_back(*i);
        }
      }
   };
    virtual void action(sim_time time, Event *e);
};

void PeriodicNotifier::action(sim_time time, Event *)
{
  unsigned int dropped = 0, failed = 0, resent = 0;
  std::cerr << "# "<< time << " / " << max;
  for (auto i = queues.begin(); i != queues.end(); i++) {
    if (*i) {
      std::cerr << ", " << (*i)->getName() << ":" << (*i)->queue_size();
    }
  }
  for (auto i = sources.begin(); i != sources.end(); i++) {
    if (*i) {
      dropped += (*i)->getDroppedPackets();
      failed  += (*i)->getFailedPackets();
      resent  += (*i)->getResendsPackets();
    }
  }
  std::cerr << ", dropped:" << dropped << ", failed:" << failed << ", resent:" << resent;
  std::cerr <<  std::endl;
}

static Node_in *get_input(const struct dag *d, int i, int n, std::vector<Queue *> q, std::vector<Join *> joins)
{
  unsigned int node = node_output(d, i, n);

  if (joins[node]) {
    Node_in *res;

    if (node_inputs(d, node) < 2) {
      abort();
    }
    res = joins[node]->get_next_input();
    if (res == nullptr) {
      abort();
    }

    return res;
  }
  if (node_inputs(d, node) > 1) {
    abort();
  }

  return q[node];
}

static unsigned int percentile(const double *pmf, double p)
{
  double sum = 0;
  unsigned int i = 0;

  while (sum + pmf[i] < p) {
    sum += pmf[i++];
  }

  return i;
}

static bool is_out_node(const struct dag *d, unsigned int n)
{
  unsigned int i;

  for (i = 0; i < d->n_nodes; i++) {
    if (d->m[n + i * d->n_nodes]) return false;
  }

  return true;
}

static unsigned int critical_path(const struct dag *d, unsigned int n)
{
  unsigned int max, i;

  if (is_out_node(d, n)) return percentile(d->nodes[n].c_pmf, 0.75);

  max = 0;
  for (i = 0; i < d->n_nodes; i++) {
    if (d->m[n + i * d->n_nodes]) {
      unsigned int p;

      p = critical_path(d, i);
      if (p > max) {
        max = p;
      }
    }
  }

  return percentile(d->nodes[n].c_pmf, 0.75) + max;
}

static RandomVar *make_random_var(const double *pmf, unsigned int size)
{
  unsigned int i;

  for (i = 0; i < size; i++) {
    if (pmf[i] == 1.0) {
      return new Delta(i);
    }
  }

  return new FileVar(pmf, size);
}

State* create_state(EventList *l, node *n, Config *config, StateSync*& state_sync, std::string name)
{
  if (n->state_type == STATE_TYPE_DISTRIBUTED || config->state_type == STATE_TYPE_DISTRIBUTED) {
    if (verbose_enabled(VerboseModules::state))
      std::cout << "Distributed state" << std::endl;
    if (state_sync == nullptr) {
      RandomVar *get_time = n->state_type == STATE_TYPE_DISTRIBUTED ? make_random_var(n->state_get_time_pmf, PMF_SIZE) : (RandomVar *)(new Delta(config->conf_get_delay));
      RandomVar *set_time = n->state_type == STATE_TYPE_DISTRIBUTED ? make_random_var(n->state_set_time_pmf, PMF_SIZE) : (RandomVar *)(new Delta(config->conf_set_delay));
      RandomVar *get_local_time = n->state_type == STATE_TYPE_DISTRIBUTED ? make_random_var(n->state_set_local_time_pmf, PMF_SIZE) : (RandomVar *)(new Delta(config->conf_set_local_delay));
      RandomVar *forward_time = n->state_type == STATE_TYPE_DISTRIBUTED ? (n->forward_time_pmf_present ? make_random_var(n->forward_time_pmf, PMF_SIZE) : nullptr) : (RandomVar *)(new Delta(config->conf_get_delay));
      state_sync = new StateSyncDist(l, get_time, set_time, get_local_time, forward_time);
      statesyncs.push_back(state_sync);
    }
    auto state = new SynchronizedState(l, state_sync, name);
    // When dot file have set state fail (< 2) then use that otherwise use global
    state->set_state_fail(n->state_fail_state == 2 ? config->state_fail : (n->state_fail_state == 1));
    return state;
  } else if (n->state_type == STATE_TYPE_REMOTE || config->state_type == STATE_TYPE_REMOTE) {
    if (verbose_enabled(VerboseModules::state))
      std::cout << "Remote state" << std::endl;
    RemoteState *state = new RemoteState(l, name);
    state->setGetBackendDelay(n->state_type == STATE_TYPE_REMOTE ? make_random_var(n->state_get_time_pmf, PMF_SIZE) : (RandomVar *)(new Delta(config->conf_get_delay)));
    state->setSetBackendDelay(n->state_type == STATE_TYPE_REMOTE ? make_random_var(n->state_set_time_pmf, PMF_SIZE) : (RandomVar *)(new Delta(config->conf_set_delay)));
    if (n->state_cached) {
      // these args are only available from dot-files
      state->setCached(n->state_cached);
      state->setGetCacheDelay(make_random_var(n->state_get_cache_time_pmf, PMF_SIZE));
      state->setSetCacheDelay(make_random_var(n->state_set_local_time_pmf, PMF_SIZE));
      state->setTTL(n->state_ttl);
      state->setMissRate(n->state_miss_rate);
      state->setWarmed(n->state_warmed);
      state->setWriteThrough(n->state_write_through);
      state->setReadThrough(n->state_read_through);
    }
    // When dot file have set state fail (< 2) then use that otherwise use global
    state->set_state_fail(n->state_fail_state == 2 ? config->state_fail : (n->state_fail_state == 1));
    return state;
  }

  return nullptr;
}

static Queue *queue_generate_helper(FileVar *c, EventList *l, Node_in *out, node* n, std::string name, Config *config, StateSync*& state_sync)
{
  Queue *res;
  bool stateful = false;
  State *state = nullptr;
  unsigned int queues_len = n->queues_len < UINT32_MAX ? n->queues_len : config->queues_len;
  unsigned int resend_queues_len = n->resend_queues_len < UINT32_MAX ? n->resend_queues_len : config->resend_queues_len;

  state = create_state(l, n, config, state_sync, name);
  if (state != nullptr) {
    stateful = true;
  }

  std::cout << "#" << name << ": PMF: 50%:" << std::fixed << std::setprecision(2) << c->percentile_prob(0.5) << " 99%:" << c->percentile_prob(0.99) << std::setprecision(3);
  if(n->p_fail_before == 0.0 && n->p_fail_during == 0.0 && n->p_fail_after == 0.0) {
    std::cout << " no failures ";
    res = new Queue(c, l, stateful ? nullptr : out, queues_len, resend_queues_len);
  } else {
    std::cout << " pfails: " << std::setprecision(3) << n->p_fail_before << ", " << n->p_fail_during << ", " << n->p_fail_after;
    FileVar *recovery = nullptr;
    if (n->p_recover_during == 1.0) {
      // not used create dummy recovery
      double prob[] = {0.0, 1.0};
      recovery = new FileVar(prob, 2, false);
      std::cout << " precover: -";
    } else if (n->p_recover_during < 1.0 && n->p_recover_during >= 0.0) {
      // based on single value
      recovery = new FileVar(n->p_recover_during);
      std::cout << " precover: " << n->p_recover_during;
    } else {
      // based on PMF
      recovery = new FileVar(n->recover_pmf, PMF_SIZE);
      std::cout << " precover PMF: 50%:" << std::fixed << std::setprecision(2) << recovery->percentile_prob(0.5) << " 99%:" << recovery->percentile_prob(0.99);
    }
    res = new FailingQueue(c, l, stateful ? nullptr : out, n->p_fail_before, n->p_fail_during, recovery, n->p_fail_after, queues_len, resend_queues_len);
  }

  if (name != "") {
    res->setName(name);
  }

  if (stateful) {
    StatefulQueue *statefulqueue = new StatefulQueue(state, l, out);
    statefulqueue->setQueue(res);
    statefulqueue->setName(name);
    res = statefulqueue;
    state->print();
    std::cout << std::endl;
  } else {
    std::cout << " stateless" << std::endl;
  }

  return res;
}

Queue *queue_generate(const struct dag *d, unsigned int i, Node_in *out, std::vector<Queue *> q, std::vector<Join *> joins, EventList *l)
{
  unsigned int outs = node_outputs(d, i);
  FileVar *c = new FileVar(d->nodes[i].c_pmf, PMF_SIZE);
  double inv_exec_rate = c->percentile_prob(0.5);
  Node_in *next;
  Queue *res;

  if (outs == 0) {
    next = create_link_to(out);
  } else if (outs == 1) {
      Node_in *target = get_input(d, i, 0, q, joins);
      next = create_link_to(target);
  } else {
    unsigned int j;
    Split *s = new Split(outs);

    for (j = 0; j < outs; j++) {
      Node_in *target = get_input(d, i, j, q, joins);
      s->add(create_link_to(target));
    }
    next = s;
    splits.push_back(s);
  }

  if (d->nodes[i].n_replicas > 1) {
    inv_exec_rate /= d->nodes[i].n_replicas;
    if (config->multiserver) {
      unsigned int queues_len = d->nodes[i].queues_len < UINT32_MAX ? d->nodes[i].queues_len : config->queues_len;
      unsigned int resend_queues_len = d->nodes[i].resend_queues_len < UINT32_MAX ? d->nodes[i].resend_queues_len : config->resend_queues_len;
      // Here it is assumed only one failure mode so if any is above 0.0 it is used (before was not previously possible either)
      double p_fail = d->nodes[i].p_fail_during > d->nodes[i].p_fail_after ? d->nodes[i].p_fail_during : d->nodes[i].p_fail_after;
      if (p_fail) {
        std::cout << "Node " << i << ": Fail = " << p_fail << std::endl;
        res = new FailingMultiServerQueue(c, l, next, p_fail, d->nodes[i].p_recover_during, d->nodes[i].n_replicas, queues_len, resend_queues_len);
      } else {
        res = new MultiServerQueue(c, l, next, d->nodes[i].n_replicas, queues_len, resend_queues_len);
      }
    } else {
      Resend resend = Resend::none;
      unsigned int t = 0;
      Collector *collector = new Collector1(next);	// FIXME: Allow selecting the collector
      unsigned int j;
      BalancedQueue *bq;

      if (d->nodes[i].type == TASK_CRITICAL) {
        resend = Resend::critical;
      } else if (d->nodes[i].type == TIMEOUT) {
        resend = Resend::timeout;
        t = d->nodes[i].tout;
      } else if (d->nodes[i].type == CPERCENT) {
        resend = Resend::timeout;
        t = percentile(d->nodes[i].c_pmf, double(d->nodes[i].tout) / 100.0);
      } else if (d->nodes[i].type == PARTIAL_DL) {
        resend = Resend::deadline;
        t = d->nodes[i].dline;
      } else if (d->nodes[i].type == DYNAMIC) {
        resend = Resend::dynamic;
        t=0;        
      }

      BalanceType bt = config->balance_type;
      if (!strcmp(d->nodes[i].lb_type, "rr")) bt = BalanceType::rr;
      if (!strcmp(d->nodes[i].lb_type, "sticky")) bt = BalanceType::sticky;
      if (!strcmp(d->nodes[i].lb_type, "semisticky")) bt = BalanceType::semisticky;
      bq = new BalancedQueue(*collector, l, next, resend, t, slotted, bt);

      StateSync *state_sync = nullptr; 

      for (j = 0; j < d->nodes[i].n_replicas; j++) {
        Queue *iq;

        iq = queue_generate_helper(c, l, nullptr, &d->nodes[i], std::string(d->nodes[i].name) + "." + std::to_string(j), config, state_sync);
        bq->addQueue(*iq);
      }

      res = bq;
    }
  } else {
    StateSync *state_sync = nullptr; 
    res = queue_generate_helper(c, l, next, &d->nodes[i], std::string(d->nodes[i].name), config, state_sync);
  }
  res->setName(d->nodes[i].name);
  res->setCriticalPath(critical_path(d, i));

  if (inv_exec_rate > 0) {
    res->exec_rate = 1.0 / inv_exec_rate;
  }
  return res;
}

Join *join_generate(const struct dag *d, Node_in *next, unsigned int i)
{
  unsigned int ins = node_inputs(d, i);

  if (ins < 2) {
    return nullptr;
  } else {
    return new Join(next, ins);
  }
}

void dag_display(const struct dag *d, std::vector<Queue *> q, sim_time t_max, bool multiserver)
{
#if 0
  for (auto &i : q) {
    if (i) {
      std::cout << "Queue " << &i - &q[0] << " was active for " << i->getActive(0) << " / " << t_max << " = " << double(i->getActive(0)) / double(t_max) << std::endl;
    } else {
      std::cout << "Position " << &i - &q[0] << " has not a queue\n";
    }
  }
#endif
  //for (i = d->n_nodes - 1; i < d->n_nodes; i--) {
  double sum_active = 0, max_active = 0, min_active = 1;
  int num_queues = 0;

  for (auto i = q.begin(); i != q.end(); i++) {
    if (*i) {
      if (multiserver) {
        std::cout << "#Queue " << i - q.begin() << " was active for " << (*i)->getActive(0) << " / " << t_max << " = " << double((*i)->getActive(0)) / double(t_max) << " (" << double((*i)->getActive(0)) / double(t_max) / d->nodes[i - q.begin()].n_replicas << ")" << std::endl;
      } else {
        unsigned int j;

        for (j = 0; j < d->nodes[i - q.begin()].n_replicas; j++) {
          double u, f, b;
          sim_time failed_time = 0;
          sim_time blocking_time = 0;

          u = double((*i)->getActive(j)) / double(t_max);
          failed_time = (*i)->getFail(j);
          blocking_time = (*i)->getBlocking(j);
          f = double(failed_time) / double(t_max);
          b = double(blocking_time) / double(t_max);
          if (u > max_active) max_active = u;
          if (u < min_active) min_active = u;
          sum_active += u;
          num_queues++;
          std::cout << "#Queue " << (*i)->getName() << " " << i - q.begin() << "." << j;
          std::cout << " active: " << (*i)->getActive(j) << " / " << t_max << " = " << u;
          std::cout << ", failed: " << failed_time << " / " << t_max << " = " << f;
          std::cout << ", blocked: " << blocking_time << " / " << t_max << " = " << b;
          std::cout << "; total: " << u + f + b << std::endl;
        }
      }
    } else {
      std::cout << "#Position " << i - q.begin() << " is not a queue\n";
    }
  }

  if (num_queues > 0) {
    std::cout << "#Total   active time: " << sum_active << std::endl;
    std::cout << "#Average active time: " << sum_active / num_queues << std::endl;
    std::cout << "#Minimum active time: " << min_active << std::endl;
    std::cout << "#Maximum active time: " << max_active << std::endl;
  }
}

void notifier_start(EventList *l, sim_time p, sim_time t_max, const std::vector<Queue *> &q, const std::vector<Source *> &s)
{
  PeriodicEvent *e = new PeriodicEvent(0, p, l);
  PeriodicNotifier *o = new PeriodicNotifier(t_max, q, s);

  e->setObject(o);
}

void find_all_paths_helper(const struct dag *d, unsigned int current,
                           std::vector<unsigned int> &path,
                           std::vector<std::vector<unsigned int>> &all_paths) {
    path.push_back(current);
    if (is_sink(d, current)) {
        all_paths.push_back(path);
        path.pop_back();
        return;
    }
    for (unsigned int i = 0; i < node_outputs(d, current); i++) {
        int next = node_output(d, current, i);
        if (next >= 0) {
            find_all_paths_helper(d, next, path, all_paths);
        }
    }
    path.pop_back();
}

std::vector<std::vector<unsigned int>> find_all_paths(const struct dag *d) {
    std::vector<unsigned int> path;
    std::vector<std::vector<unsigned int>> all_paths;
    find_all_paths_helper(d, 0, path, all_paths);
    return all_paths;
}

Link *create_link_to(Node_in *target)
{
  Link *link = new Link(target);
  dag_links.push_back(link);
  return link;
}
