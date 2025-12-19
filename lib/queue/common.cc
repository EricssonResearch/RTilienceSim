/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "sporadicevent.hh"
#include "packet.hh"
#include "queue.hh"
#include "replicatedqueue.hh"
#include "balancedqueues.hh"
#include "flows.hh"
#include "verbose.hh"
#include "common.hh"

Config *config;

bool verbose_enabled(VerboseModules module) {
    if (config == nullptr || !config->verbose) return false;
    return config->verbose_modules.find(module) != config->verbose_modules.end();
}
