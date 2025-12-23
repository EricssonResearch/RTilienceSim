/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>

#include "workers.hh"

std::ostream& operator<<(std::ostream& os, const Worker& w)
{
  os << "Worker: " << w.name;
  os << " - " << w.cores;
  os << " | Scheduler: " << w.scheduler;

  return os;
}

std::map<std::string, std::string> Workers::cfg_read(std::string fname)
{
  std::string line;
  std::fstream in_file(fname);
  std::map<std::string, std::string> res;

  while(std::getline(in_file, line)) {
    std::istringstream line_string(line);
    std::string key, value;

    if (std::getline(line_string, key, '=')) {
      if (std::getline(line_string, value)) {
        res[key] = value;
      }
    }
  }

  return res;
}

unsigned int Workers::cores_parse(std::string s)
{
  int res;
  
  res = std::stol(s, nullptr, 0);
  if (res < 0) {
    res = 0;
  }

  return res;
}

int Workers::parse(std::string fname)
{
  std::map<std::string, std::string> cfg;
  std::istringstream iss;
  std::string w;

  cfg = cfg_read(fname);
  if (cfg.find("WORKERS") == cfg.end()) {	// No "WORKERS=" found
    return -1;
  }
  iss.str(cfg["WORKERS"]);

  while (std::getline(iss, w, ' ')) {
    Worker *worker = new Worker(w);
    workers.push_back(worker);
  }
  
  for (const auto &w : workers) {
    unsigned int m;

    if (cfg.find(w->getName() + ":m") != cfg.end()) {
      m = cores_parse(cfg[w->getName() + ":m"]);
      if (m > 0) {
        w->setCores(m);
      }
    }
    if (cfg.find(w->getName() + ":sched") != cfg.end()) {
      w->setSched(cfg[w->getName() + ":sched"]);
    }
  }

  if (cfg.find("MAPPING") != cfg.end()) {
    iss.str(cfg["MAPPING"]);
    iss.clear();

    while (std::getline(iss, w, ' ')) {
      std::string task, worker;
      std::istringstream ms;

      ms.str(w);
      if (std::getline(ms, task, '-')) {
        if (std::getline(ms, worker)) {
          mappings[task] = worker;
        }
      }
    }
  
    for (const auto &m : mappings) {
      if (cfg.find(m.first + ":sched") != cfg.end()) {
        sched_attr[m.first] = cfg[m.first + ":sched"];
      }
    }
  }

  return 0;
}
