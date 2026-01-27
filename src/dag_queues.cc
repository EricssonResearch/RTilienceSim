/* Copyright (c) 2024-2026 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <random>
#include <string>

#include <cstdlib>
#include <cstring>
#include <cassert>

#include <getopt.h>

#include <unistd.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "periodicevent.hh"
#include "randomvar.hh"
#include "uniformvar.hh"
#include "filevar.hh"
#include "sporadicevent.hh"
#include "statobject.hh"
#include "log.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "vallog.hh"
#include "valdistribution.hh"
#include "packet.hh"
#include "queue.hh"
#include "multiserverqueue.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "statefulqueue.hh"
#include "synchronizedstate.hh"
#include "source.hh"
#include "packetqueue.hh"
#include "split.hh"
#include "join.hh"
#include "link.hh"
#include "sink.hh"
#include "flows.hh"

extern "C" {
#include "dag.h"
#include "dag_io.h"
}

#include "dag_utils.hh"
#include "dag_validation.hh"
#include "verbose.hh"
#include "common.hh"
#include "sinksplitting.hh"
#include "splitting.hh"

EventList *l;

EventList *eventlist_generate()
{
  return new EventList();
}

std::vector<Queue *> q;
std::vector<Join *> joins;

Sink *sink;

static double dkw_confidence;
static const char *resp_times_file;

Sink *sink_generate()
{
  if (config->splitting) {
    return new SinkSplitting(0, config->t_max);
  } else {
    if (resp_times_file) {
      return new Sink(resp_times_file, config->t_max);
    } else {
      return new Sink(config->t_max);
    }
  }
}

Source *source_generate(const struct dag *d, unsigned int i, unsigned int j)
{
  unsigned int outs = node_outputs(d, i);

  if (outs == 0) {
    abort();
  } else {
    FileVar *c = new FileVar(d->nodes[i].c_pmf, PMF_SIZE);
    Node_in *next;

    if (outs == 1) {
      Node_in *target = q[node_output(d, i, 0)];		// FIXME! Check if node_inputs(d, i) > 1!!!
      next = create_link_to(target);
    } else {
      unsigned int j;
      Split *s = new Split(outs);

      for (j = 0; j < outs; j++) {
        Node_in *target = q[node_output(d, i, j)];	// FIXME! Check if node_inputs(d, i) > 1!!!
        s->add(create_link_to(target));
      }
      next = s;
      splits.push_back(s);
    }
    long long int offset = 0;
    if (d->nodes[i].offset_type == OFFSET_TYPE_UNIFORM) {
      // For uniform we spread all sources evenly over the max period
      offset = (c->getMax() * d->nodes[i].n_replicas) / j;
    } else if (d->nodes[i].offset_type == OFFSET_TYPE_UNIPROB) {
      // Draw offset from uniform distribution with c->getMax() as max
      UniformVar u(0, c->getMax());
      offset = u.sample();
    } // other offset types currently are all using offset = 0

    return new Source(c, l, next, offset);
  }
}

static void print_help(const char *s)
{
  std::cerr << "Usage: " << s << "[-l <max_t>] [-q <qlen>] [-Q <resend qlen>] [-s <rnd_seed>] [-n <notify>] [-f <pfail>] [-h <phealthy>] [-m] [-x] [-T {distributed | remote}] [-S <set-delay>] [-G <get-delay>] [-B {rr | sticky}] [-F] [-v {all,state,dag,flow,splitting}] [-t <trace-file>] [-X <splitting-conf-file>] [-o <cdf-output-file>] [-O <response times file> <dag.dot-file>" << std::endl;
  std::cerr << "-l <max_t>                  simulation time" << std::endl;
  std::cerr << "-q <qlen>                   queue length" << std::endl;
  std::cerr << "-Q <resend qlen>            resend queue length" << std::endl;
  std::cerr << "-n <notify>                 nbr of progress reports" << std::endl;
  std::cerr << "-s <rnd_seed>               random seed" << std::endl;
  std::cerr << "-r                          enable internal randgen" << std::endl;
  std::cerr << "-t <trace-file>             trace output file" << std::endl;
  std::cerr << "-f <pfail>                  fail probability" << std::endl;
  std::cerr << "-h <phealthy>               healing probability" << std::endl;
  std::cerr << "-m                          enable multiserver" << std::endl;
  std::cerr << "-x                          enable slotted" << std::endl;
  std::cerr << "-T <distributed | remote>   enable stateful, set type" << std::endl;
  std::cerr << "                            per node in dot-file: state_type=\"<type>\"" << std::endl;
  std::cerr << "-S <set-delay>              state set delay" << std::endl;
  std::cerr << "-G <get-delay>              state get delay" << std::endl;
  std::cerr << "-B {rr | sticky | semisticky} select load balancing, RR is default" << std::endl;
  std::cerr << "-v {all,state,              verbose comma seperated string of modules" << std::endl;
  std::cerr << "    dag,balance,trace}      " << std::endl;
  std::cerr << "-F                          state will fail when queue fails" << std::endl;
  std::cerr << "                            per node in dot-file: fail_state=\"1\"" << std::endl;
  std::cerr << "-X <splitting-conf-file>    activates splitting according to the" << std::endl;
  std::cerr << "                            target splitting config file" << std::endl;
  std::cerr << "-o <cdf-output-file>        write the generated CDF to the target file" << std::endl;
  std::cerr << "-O <fname>                  save all the response times to 'fname'" << std::endl;
  std::cerr << "-C <p>                      send 'p' packets, then clone the state" << std::endl;
  std::cerr << "                            and finish simulating both the original" << std::endl;
  std::cerr << "                            and the cloned state; results should match" << std::endl;
  std::cerr << "                            (to be used only for testing clone)" << std::endl;
  std::cerr << "-e <confidence>             set the confidence level for DKW confidence bands" << std::endl;
}

static const char *args_parse(int argc, char *argv[])
{
  int opt;

  while ((opt = getopt(argc, argv, "rs:l:q:Q:n:f:h:mxT:S:G:B:v:t:FX:o:O:C:e:")) != -1) {
    switch (opt) {
      case 'r':
        RandomVar::use_internal();
        break;
      case 's':
        config->seed = atoi(optarg);
        break;
      case 'l':
        config->t_max = atoll(optarg);
        break;
      case 'q':
        config->queues_len = atoi(optarg);
        break;
      case 'Q':
        config->resend_queues_len = atoi(optarg);
        break;
      case 'n':
        config->notify = atoi(optarg);
        break;
      case 'f':
        config->global_pfail = atof(optarg);
        break;
      case 'h':
        config->global_pheal = atof(optarg);
        break;
      case 'm':
        config->multiserver = true;
        break;
      case 'x':
        set_slotted(true);
        break;
      case 'T':
        config->stateful = true;
        if (!strcmp(optarg, "distributed")) config->state_type = STATE_TYPE_DISTRIBUTED;
        if (!strcmp(optarg, "remote")) config->state_type = STATE_TYPE_REMOTE;
        break;
      case 'S':
        config->conf_set_delay = atoi(optarg);
        break;
      case 'G':
        config->conf_get_delay = atoi(optarg);
        break;
      case 'B':
        if (!strcmp(optarg, "rr")) config->balance_type = BalanceType::rr;
        if (!strcmp(optarg, "sticky")) config->balance_type = BalanceType::sticky;
        if (!strcmp(optarg, "semisticky")) config->balance_type = BalanceType::semisticky;
        break;
      case 'v':
        config->verbose = true;
        if (!strcmp(optarg, "drop") || !strcmp(optarg, "all")) config->verbose_modules.insert(VerboseModules::drop);
        if (!strcmp(optarg, "state") || !strcmp(optarg, "all")) config->verbose_modules.insert(VerboseModules::state);
        if (!strcmp(optarg, "dag") || !strcmp(optarg, "all")) config->verbose_modules.insert(VerboseModules::dag);
        if (!strcmp(optarg, "balance") || !strcmp(optarg, "all")) config->verbose_modules.insert(VerboseModules::balance);
        if (!strcmp(optarg, "splitting") || !strcmp(optarg, "all")) config->verbose_modules.insert(VerboseModules::splitting);
        if (!strcmp(optarg, "trace") || !strcmp(optarg, "all")) config->verbose_modules.insert(VerboseModules::trace);
        break;
      case 't':
        // open tracefile for writing as a std iostream and store in config
	Packet::tf.open(optarg, std::ios::out);
        if (!Packet::tf.is_open()) {
          std::cerr << "Could not open tracefile: " << optarg << std::endl;
          exit(EXIT_FAILURE);
        } else {
	  Packet::trace_enabled = true;
        }
        break;
      case 'F':
        config->state_fail = true;
        break;
      case 'X':
        config->splitting = true;
        config->splitting_config = read_splitting_config(optarg);
        break;
      case 'o':
        config->cdf_dump = true;
        config->cdf_dump_path = optarg;
        break;
      case 'O':
        resp_times_file = optarg;
        break;
      case 'C':
        config->run_and_clone = atoi(optarg);
        break;
      case 'e':
        dkw_confidence = atof(optarg);
        break;
      default:
        print_help(argv[0]);
        exit(EXIT_FAILURE);
    }
  }

  if (optind >= argc) {
    print_help(argv[0]);

    exit(EXIT_FAILURE);
  }

  return argv[optind];
}

void cleanup(struct dag *d, std::vector<Source *> &sources)
{
  for (auto &source: sources) {
    if (source) {
      delete source;
    }
  }
  for (auto &queue : q) {
    if (queue) {
      delete queue;
    }
  }
  for (auto &s : splits) {
    delete s;
  }
  for (auto &j : joins) {
    delete j;
  }
  for (auto &s : statesyncs) {
    delete s;
  }
  for (auto &l : dag_links) {
    delete l;
  }

  dag_release(d);

  if (Packet::trace_enabled) {
    Packet::tf.close();
  }

  if (config->cdf_dump) {
    sink->write_cdf(config->cdf_dump_path); // This should be json!
  }

}

void cleanup_cloned(EventList *cloned, std::vector<Source *> &sources)
{
  Source *source1 = CAST(cloned->cache->get_clone(sources[0]), Source *);
  source1->delete_stats();

  for (auto &source: sources) {
    Source *source1 = CAST(cloned->cache->get_clone(source), Source *);

    if (source1) {
      delete source1;
    }
  }
  for (auto &queue : q) {
    Queue *q1 = CAST(cloned->cache->get_clone(queue), Queue *);
    if (q1) {
      delete q1;
    }
  }
  for (auto &s : splits) {
    Split *s1 = CAST(cloned->cache->get_clone(s), Split *);
    delete s1;
  }
  for (auto &j : joins) {
    Join *j1 = CAST(cloned->cache->get_clone(j), Join *);
    delete j1;
  }
  for (auto &s : statesyncs) {
    StateSync *s1 = CAST(cloned->cache->get_clone(s), StateSync *);
    delete s1;
  }
  for (auto &l : dag_links) {
    Link *l1 = CAST(cloned->cache->get_clone(l), Link *);
    delete l1;
  }
  Sink *sink1 = CAST(cloned->cache->get_clone(sink), Sink *);
  delete sink1;
  delete cloned;
}

int main(int argc, char *argv[])
{
  struct dag *d;
  unsigned int i;
  std::vector<Source *> sources;
  const char *fname;
  unsigned long int sent_packets = 0;
  config = new Config();

  fname = args_parse(argc, argv);
  d = dag_read(fname);
  if (!d) {
    std::cerr << "Could not parse dag file: " << fname << std::endl;
    exit(EXIT_FAILURE);
  }

  // set per node failure and recovery from cmd line if not specified in dot file
  for (i = 0; i < d->n_nodes; i++) {
    if (node_inputs(d, i) == 0) {
      // Don't add failures to sources
      continue;
    }
    bool during = d->nodes[i].p_recover_during < 1.0 || (config->global_pheal < 1.0 && config->global_pheal >= 0.0);
    if (!during && d->nodes[i].p_fail_after == 0.0 && config->global_pfail > 0.0 && config->global_pfail <= 1.0) {
      d->nodes[i].p_fail_after = config->global_pfail;
    }
    if (during && d->nodes[i].p_fail_during == 0.0 && config->global_pfail > 0.0 && config->global_pfail <= 1.0) {
      d->nodes[i].p_fail_during = config->global_pfail;
    }
    if (during && d->nodes[i].p_recover_during == 1.0 && config->global_pheal >= 0.0 && config->global_pheal < 1.0) {
      d->nodes[i].p_recover_during = config->global_pheal;
    }
    if (d->nodes[i].c_pmf[0] > 0) {
      if (node_inputs(d, i) > 0) {
        std::cout << "#WARNING: 0 execution time is possible... Strange effects might happen!\n";
      } else {
        std::cout << "#WARNING: 0 inter-arrival time is possible... Results will not match with dag-mc!!!\n";
      }
    }
  }

  if (!validate_dag_config(d, config->state_type, config->conf_get_delay, config->conf_set_delay, 
                           config->multiserver, config->state_fail)) {
    std::cerr << "Error: DAG configuration validation failed" << std::endl;
    exit(EXIT_FAILURE);
  }

  dag_display(d);
  l = eventlist_generate();
  sink = sink_generate();
  if (config->seed < 0) {
    config->seed = time(NULL);
  }
  std::cout << "#Setting seed " << config->seed << std::endl;
  srand(config->seed);
  RandomVar::srand(config->seed);
  q.resize(d->n_nodes);
  joins.resize(d->n_nodes);
  int first_node = 0;
  double min_exec_rate = INFINITY;

  // generate queues, sinks and sources based on the nodes in the DAG
  for (i = d->n_nodes - 1; i < d->n_nodes; i--) {
    unsigned int j;

    if (verbose_enabled(VerboseModules::dag)) std::cout << "#Creating Node " << i << std::endl;
    if (node_inputs(d, i) > 0) {
      q[i]     = queue_generate(d, i, sink, q, joins, l);
      joins[i] = join_generate(d, q[i], i);
    } else {
      q[i] = nullptr;
      if (sources.size() != 0 && first_node != node_output(d, i, 0)) {
        std::cerr << "ERROR: DAG with multiple sources with differrent first nodes...\n";
        exit(-1);
      }
      first_node = node_output(d, i, 0);
      for (j = 0; j < d->nodes[i].n_replicas; j++) {
        Source *s;

        s = source_generate(d, i, j);
        FLOW::flow_add(s->getFlowID(), d->deadline);
        sources.push_back(s);
      }
      std::cout << "#Source (M=" << d->nodes[i].n_replicas << "): " << sources.back()->to_string();
    }
    if (verbose_enabled(VerboseModules::dag)) {
      unsigned int n;

      n = node_outputs(d, i);
      for (j = 0; j < n; j++) {
        std::cout << "#\tOutput to " << node_output(d, i, j) << std::endl;
      }
    }
  }
  // normalize min_exec_rate
  if (min_exec_rate == 0.0 || min_exec_rate == INFINITY) {
    min_exec_rate = 1.0;
  }
  for (i = d->n_nodes - 1; i < d->n_nodes; i--) {
    if (q[i] != nullptr) {
      q[i]->exec_rate /= min_exec_rate;
    }
  }
  if (config->notify) {
    notifier_start(l, config->t_max / config->notify, config->t_max, q, sources);
  }

  if (config->splitting) {
      run_splitting(l, q, sink, splits, statesyncs, sources, joins, find_all_paths(d));
  } else {
    if (config->run_and_clone) {
      Sink *sink1;
      EventList *el1;
      //Source *source1;

      l->set_last_time(config->t_max);
      // Simulate the first "run_and_clone" packets 
      l->run_conditionally([&sources](void){return sources[0]->getPackets() < config->run_and_clone;});
      std::cout << "Ran for " << config->run_and_clone << " packets; now cloning...  " /*<< std::endl*/;

      // Clone the event list, and get references to the cloned sink and source
      el1 = l->clone();
      if (el1 == nullptr) {
        std::cerr << "ERROR: cloning an empty queue? The simulation lenght is probably too short" << std::endl;
	cleanup(d, sources);

	return -1;
      }
      std::cout << "Cloned!!!" << std::endl;
      sink1 = CAST(el1->cache->get_clone(sink), Sink *);
      sink->print();
      sink1->print();
      //source1 = CAST(el1->cache->get_clone(sources[0]), Source *);

      // Save the random seed
      int old_seed = RandomVar::grand();

      // Simulate the cloned eventlist too... Results should match
      el1->run(config->t_max);
      sink1->print();
      cleanup_cloned(el1, sources);

      // Restore the saved random seed
      RandomVar::srand(old_seed);
    }
    l->run(config->t_max);
  }
  if (config->splitting) {
    sink->print();
  } else {
    // Only standard sink have support for dkw_confidence
    sink->print(true, dkw_confidence);
  }

  double routed = double(sources[0]->getRoutedPackets() == 0 ? sources[0]->getPassedPackets() : sources[0]->getRoutedPackets());

  std::cout << "#Stats:" << std::endl;
  std::cout << "#Generated Packets: " << std::right << std::setw(10) << sources[0]->getGeneratedPackets() << std::endl;
  std::cout << "#Dropped   Packets: " << std::right << std::setw(10) << sources[0]->getDroppedPackets();
  if (routed) std::cout << " /Routed= " << double(sources[0]->getDroppedPackets()) / routed;
  std::cout << std::endl;
  std::cout << "#Failed    Packets: " << std::right << std::setw(10) << sources[0]->getFailedPackets();
  if (routed) std::cout << " /Routed= " << double(sources[0]->getFailedPackets()) / routed;
  std::cout << std::endl;
  std::cout << "#Resend    Packets: " << std::right << std::setw(10) << sources[0]->getResendsPackets();
  if (routed) std::cout << " /Routed= " << double(sources[0]->getResendsPackets()) / routed;
  std::cout << std::endl;
  std::cout << "#Routed    Packets: " << std::right << std::setw(10) << (sources[0]->getRoutedPackets() == 0 ? sources[0]->getPassedPackets() : sources[0]->getRoutedPackets()) << std::endl;
  for (auto &s : sources) {
    sent_packets += s->getPackets();
  }
  std::cout << "#Sink / Source:     " << sink->getPackets() << " / " << sent_packets << " = " << double(sink->getPackets()) / double(sent_packets) << std::endl;

  dag_display(d, q, config->t_max, config->multiserver);

  cleanup(d, sources);
  //delete l;

  return 0;
}
