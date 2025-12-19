/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <vector>

#include <cstdlib>
#include <cstring>
#include <cassert>

#include <getopt.h>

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
#include "log.hh"
#include "distribution.hh"
#include "valobject.hh"
#include "valdistribution.hh"
#include "vallog.hh"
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
#include "sink.hh"
#include "flows.hh"

extern "C" {
#include "dag.h"
#include "dag_io.h"
}

#include "dag_utils.hh"
#include "verbose.hh"
#include "common.hh"

EventList l;
std::vector<Queue *> q;
std::vector<Join *> joins;

class Client {
    Source source;
    Sink sink;
  public:
    Client(RandomVar *interarrival, EventList *l, Node_in *next): source(interarrival, l, next), sink(config->t_max) {
    }

    Sink *getSink(void) {
      return &sink;
    }
    Source *getSource(void) {
      return &source;
    }
    void report(void) {
      sink.print();

      std::cout << "Sink / Source:     " << sink.getPackets() << " / " << source.getPackets() << " = " << double(sink.getPackets()) / double(source.getPackets()) << std::endl;
}
};

#define MAX_CLIENTS 16
class Output: public Node_in {
    Node_in *sink[MAX_CLIENTS];
  public:
    Output(void): sink{nullptr} {};
    void setOut(Node_in *s, unsigned int i) {
      sink[i] = s;
    }
    virtual void arrival(sim_time time, Packet *p) {
      unsigned int id = p->getFlowID();
      sink[id]->arrival(time, p);
    };

    virtual ClonableObject *clone(ObjectCache *cache);
};

ClonableObject *Output::clone(ObjectCache *cache)
{
  Output *res = new Output;
  unsigned int i;

  for (i = 0; i < MAX_CLIENTS; i++) {
    res->sink[i] = CAST(cache->clone(sink[i]), Output *);
  }

  return res;
}

Output *output;

Output *out_generate(void)
{
  return new Output;
}

static void print_help(const char *s)
{
  std::cerr << "Usage: " << s << " [-l max_t] [-q qlen] <DAG file name> {<client file name>}" << std::endl;
}

struct Experiment {
  const char *dag_fname;
  const char *client_fname[MAX_CLIENTS];
  unsigned int clients;
  Experiment(char *args[], unsigned int n): clients(n - 1) {
    unsigned int i;

    dag_fname = args[0];
    for (i = 1; i < n; i++) {
      client_fname[i - 1] = args[i];
    }
  }
};

static const Experiment *args_parse(int argc, char *argv[])
{
  int opt;
  Experiment *res;

  while ((opt = getopt(argc, argv, "l:q:n:mS:G:")) != -1) {
    switch (opt) {
      case 'l':
        config->t_max = atoll(optarg);
        break;
      case 'q':
        config->queues_len = atoi(optarg);
        break;
      case 'n':
        config->notify = atoi(optarg);
        break;
      case 'm':
        config->multiserver = true;
        break;
      case 't':
        if (!strcmp(optarg, "distributed")) {
          config->state_type = STATE_TYPE_DISTRIBUTED;
          config->stateful = true;
        } else if (!strcmp(optarg, "cached")) {
          config->state_type = STATE_TYPE_REMOTE;
          config->stateful = true;
        }
        break;
      case 'S':
        config->conf_set_delay = atoi(optarg);
        break;
      case 'G':
        config->conf_get_delay = atoi(optarg);
        break;
      default:
        print_help(argv[0]);
        exit(EXIT_FAILURE);
    }
  }

  if (optind + 1 >= argc) {
    print_help(argv[0]);

    exit(EXIT_FAILURE);
  }
  res = new Experiment(argv + optind, argc - optind);

  return res;
}


int main(int argc, char *argv[])
{
  struct dag *d;
  unsigned int i;
  Node_in *input = nullptr;
  const Experiment *e;
  RandomVar *client_it[MAX_CLIENTS];
  Client *client[MAX_CLIENTS];
  config = new Config();

  e = args_parse(argc, argv);
  d = dag_read(e->dag_fname);
  for (i = 0; i < e->clients; i++) {
    client_it[i] = new FileVar(e->client_fname[i]);
  }

  dag_display(d);
  output = out_generate();
  q.resize(d->n_nodes);
  joins.resize(d->n_nodes);
  for (i = d->n_nodes - 1; i < d->n_nodes; i--) {
    unsigned int j;
    unsigned int n;

    std::cout << "Creating Node " << i << std::endl;
    if (node_inputs(d, i) > 0) {
      q[i]     = queue_generate(d, i, output, q, joins, &l);
      joins[i] = join_generate(d, q[i], i);
    } else {
      q[i] = queue_generate(d, i, output, q, joins, &l);
      if (input != nullptr) {
        std::cerr << "ERROR: DAG with multiple inputs...\n";

	exit(-1);
      }
      input = q[i];
    }
    n = node_outputs(d, i);
    for (j = 0; j < n; j++) {
      std::cout << "\tOutput to " << node_output(d, i, j) << std::endl;
    }
  }
  for (i = 0; i < e->clients; i++) {
    client[i] = new Client(client_it[i], &l, input);
    output->setOut(client[i]->getSink(), i);
    FLOW::flow_add(client[i]->getSource()->getFlowID(), d->deadline);
  }

  if (config->notify) {
    std::vector<Source *> sources;

    for (i = 0; i < e->clients; i++) {
      sources.push_back(client[i]->getSource());
    }
    notifier_start(&l, config->t_max / config->notify, config->t_max, q, sources);
  }

  l.run(config->t_max);

  std::cout << "Stats:" << std::endl;
  std::cout << "Generated Packets: " << client[0]->getSource()->getGeneratedPackets() << std::endl;
  std::cout << "Dropped   Packets: " << client[0]->getSource()->getDroppedPackets()   << std::endl;

  for (i = 0; i < e->clients; i++) {
    std::cout << "Client " << i << std::endl;
    client[i]->report();
  }

  dag_display(d, q, config->t_max, config->multiserver);

  return 0;
}
