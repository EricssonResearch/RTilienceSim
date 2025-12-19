/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class Sink: public Node_in {
  protected:
    sim_time t_max;
    unsigned long int cnt;
    ValueDistribution d;
    ValueLog *rtimes;
    ValueDistribution inter_arrival;
    std::map<unsigned int, std::pair<unsigned int, sim_time>> last_arrival;
  public:
    Sink(sim_time max): t_max(max), cnt(0), rtimes(nullptr) {};
    Sink(const char *fname, sim_time max): t_max(max), cnt(0), rtimes(new ValueLog(fname)) {};
    virtual ~Sink() {};
    virtual void arrival(sim_time time, Packet *p);
    virtual void print(void);
    virtual void print(bool iat_asit, double conf);
    unsigned long int getPackets(void) {
      return cnt;
    }
    virtual ClonableObject *clone(ObjectCache *c);
    virtual void write_cdf(std::string cdf_dump_path);
};
