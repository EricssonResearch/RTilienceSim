/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <sstream>

#include "simobject.hh"
#include "queuableentity.hh"
#include "priorityqueue.hh"
#include "clonableobject.hh"
#include "event.hh"
#include "eventlist.hh"
#include "randomvar.hh"
#include "sporadicevent.hh"
#include "statobject.hh"
#include "distribution.hh"
#include "log.hh"
#include "valobject.hh"
#include "valdistribution.hh"
#include "vallog.hh"

#include "packet.hh"
#include "queue.hh"
#include "sink.hh"
#include "flows.hh"

struct lambda_extract {
  private:
    double my_sum;
  public:
    std::vector<unsigned int> data_points;
    std::vector<unsigned int> counts;
    std::vector<double> pmf_values;
    std::vector<double> cdf_values;
    lambda_extract(): my_sum(0) {}
    bool operator()(sim_time v, long long int c, double p) {
      my_sum += p;
      data_points.push_back(v);
      counts.push_back(c);
      pmf_values.push_back(p);
      cdf_values.push_back(my_sum);

      return true;
    };
};

struct lambda_print {
  private:
    double my_sum = 0;
    std::string prefix;
    double epsilon;
  public:
    lambda_print(std::string prefix, double e): my_sum(0), prefix(prefix), epsilon(e) {}
    bool operator()(sim_time v, long long int, double p) {
      my_sum += p;
      std::cout << prefix << v << " " << std::fixed << std::setprecision(12) << p << " " << std::fixed << std::setprecision(12) << my_sum;
      if (epsilon > 0) {
        std::cout << " " << std::fixed << std::setprecision(12) << std::max(0.0, my_sum - epsilon);
        std::cout << " " << std::fixed << std::setprecision(12) << std::min(1.0, my_sum + epsilon);
      }
      std::cout << std::endl;

      return true;
    };
};

struct lambda_sit_print {
  private:
    double my_sum = 0;
    std::string prefix;
    unsigned long int cnt;
    unsigned int flows;
    sim_time t_max;
  public:
    lambda_sit_print(std::string prefix, unsigned long int cnt, unsigned int flows, sim_time max):  my_sum(0), prefix(prefix), cnt(cnt), flows(flows), t_max(max){}
    bool operator()(sim_time v, long long int, double p) {
      // v * p * cnt / (t_max * flows)
      double sit = v * p * cnt / (t_max * flows);  //FIXME with splitting we don't simulate for t_max get time instead!
      my_sum += sit;
      std::cout << prefix << v << " " << std::fixed << std::setprecision(12) << sit << " " << std::fixed << std::setprecision(12) << 1.0 - my_sum << std::endl;

      return true;
    };
};

void Sink::arrival(sim_time time, Packet *p)
{
  sim_time r;

  cnt++;
  r = p->response_time(time);
  //std::cout << "R = " << r << " at " << time << std::endl;
  d.insert(r);
  if (rtimes) rtimes->insert(r);

  // Derive inter-arrival distribution within deadline
  if (FLOW::deadline_get(p->getFlowID()) == 0 || r < FLOW::deadline_get(p->getFlowID())) {
    std::map<unsigned int, std::pair<unsigned int, sim_time>>::iterator i = last_arrival.find(p->getFlowID());
    sim_time last_time = (i == last_arrival.end()) ? 0 : i->second.second;
    unsigned int last_pkt_id = (i == last_arrival.end()) ? 0 : i->second.first;
    if (p->getPktID() > 0 && last_pkt_id < p->getPktID() - 1) {
      // we have a service interruption, i.e. a packet was dropped
      inter_arrival.insert(time - last_time);
      // TODO compensate for the granularity of the inter-arrival distribution
    }
    last_arrival[p->getFlowID()] = std::make_pair(p->getPktID(), time);
  }
  delete p;
}

void Sink::print(bool iat_asit, double conf)
{
  std::cout << "#Received " << cnt << " packets!" << std::endl;
  std::cout << "#Response times CDF:" << std::endl;
  //std::cout << "Confidence band (" << conf << ") size: " << std::fixed << std::setprecision(12) << d.getDKW_epsilon(conf) << std::endl;
  d.process(lambda_print("", conf > 0 ? d.getDKW_epsilon(conf) : 0.0));
  if (iat_asit) {
    std::cout << "#Inter-arrival sink times CDF:" << std::endl;
    inter_arrival.process(lambda_print("# ", 0));
    std::cout << "#ASIT reverse CDF:" << std::endl;
    inter_arrival.process(lambda_sit_print("#% ", inter_arrival.getN(), last_arrival.size(), t_max), true);
  }
}

void Sink::print(void)
{
  print(true, 0.0);
}

ClonableObject *Sink::clone(ObjectCache *cache)
{
  Sink *res = new Sink(t_max);

  cache->insert(this, res);
  res->cnt = cnt;
  res->d = d;
  res->inter_arrival = inter_arrival;
  res->last_arrival = last_arrival;

  return res;
}

void Sink::write_cdf(std::string cdf_dump_path)
{

  lambda_extract extractor;
  d.process(std::ref(extractor));
  
  std::string data_points_str = "[";
  std::string counts_str = "[";
  std::stringstream pmf_values_stream;
  std::stringstream cdf_values_stream;

  pmf_values_stream << "[";
  cdf_values_stream << "[";

  std::string delimiter = ",";
  for (unsigned int i = 0; i < extractor.data_points.size(); i++) {
    if (i == extractor.data_points.size() - 1) {
      delimiter = "]";
    }
    data_points_str += std::to_string(extractor.data_points[i]) + delimiter;
    counts_str += std::to_string(extractor.counts[i]) + delimiter;
    pmf_values_stream << std::fixed << std::setprecision(12) << extractor.pmf_values[i] << delimiter;
    cdf_values_stream << std::fixed << std::setprecision(12) << extractor.cdf_values[i] << delimiter;
  }

  std::ofstream cdf_file(cdf_dump_path + ".json");
  if (!cdf_file.is_open()) {
    std::cerr << "Could not open cdf dump file: " << cdf_dump_path + ".json" << std::endl;
    exit(1);
  }

  cdf_file << "{" << std::endl;
  cdf_file << "\t\"data_points\": " + data_points_str + "," << std::endl;
  cdf_file << "\t\"counts\": " + counts_str + "," << std::endl;
  cdf_file << "\t\"pmf_values\": " + pmf_values_stream.str() + "," << std::endl;
  cdf_file << "\t\"cdf_values\": " + cdf_values_stream.str() + "," << std::endl;
  cdf_file << "\t\"total_samples\": "  << cnt << std::endl;
  cdf_file << "}" << std::endl;

  cdf_file.close();
}
