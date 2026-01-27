/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <fstream>
#include <iostream>
#include <cstring>
#include "verbose.hh"
#define INVALID_TIME (sim_time) -1

class Packet;

class TimeTrack {
  protected:
    std::string name;
    std::string subname;
    sim_time arrival_time;
    sim_time stateful_time;
    sim_time get_state_time;
    sim_time queue_time;
    sim_time exec_start_time;
    sim_time exec_stop_time;
    sim_time set_state_time;
    sim_time end_time;
    sim_time drop_time;
    sim_time fail_time;
    sim_time join_time;
    sim_time dedup_time;
    std::string reason;
  public:
    TimeTrack(): arrival_time(INVALID_TIME), stateful_time(INVALID_TIME), get_state_time(INVALID_TIME), queue_time(INVALID_TIME), exec_start_time(INVALID_TIME), exec_stop_time(INVALID_TIME), set_state_time(INVALID_TIME), end_time(INVALID_TIME), drop_time(INVALID_TIME), fail_time(INVALID_TIME), join_time(INVALID_TIME), dedup_time(INVALID_TIME), reason("") {};
    void setArrivalTime(sim_time t, std::string name) {
        this->name = name;
        arrival_time = t;
    }
    void setStatefulTime(sim_time t, std::string subname) {
        this->subname = subname;
        stateful_time = t;
    }
    void setGetStateTime(sim_time t) {
      get_state_time = t;
    }
    void setSubname(std::string sb) {
        subname = sb;
    }
    void setQueueTime(sim_time t) {
        queue_time = t;
    }
    void setExecStartTime(sim_time t) {
        exec_start_time = t;
    }
    void setExecStopTime(sim_time t) {
      exec_stop_time = t;
    }
    void setSetStateTime(sim_time t) {
      set_state_time = t;
    }
    void setEndTime(sim_time t) {
      end_time = t;
    }
    void setDropTime(sim_time t) {
      drop_time = t;
    }
    void setFailTime(sim_time t) {
      fail_time = t;
    }
    void setJoinTime(sim_time t) {
      join_time = t;
    }
    void setDedupTime(sim_time t) {
      dedup_time = t;
    }
    void setReason(std::string r) {
      reason = r;
    }
    void addReason(std::string r) {
      reason += " " + r;
    }
    void clear(void);
    virtual void print(void) {}
    virtual void to_string(char *buf, size_t n) {
      sim_time base = INVALID_TIME;
      if (arrival_time != INVALID_TIME) base = arrival_time;
      else if (stateful_time != INVALID_TIME) base = stateful_time;
      else if (get_state_time != INVALID_TIME) base = get_state_time;
      else if (queue_time != INVALID_TIME) base = queue_time;
      else if (exec_start_time != INVALID_TIME) base = exec_start_time;
      
      snprintf(buf, n,
        "%lf %s %s %s %s %s %s %s %s %s %s %s %s\n",
        (double)base,
        (stateful_time != INVALID_TIME ? std::to_string(stateful_time - base).c_str() : "-"),
        (get_state_time != INVALID_TIME ? std::to_string(get_state_time - base).c_str() : "-"),
        (queue_time != INVALID_TIME ? std::to_string(queue_time - base).c_str() : "-"),
        (exec_start_time != INVALID_TIME ? std::to_string(exec_start_time - base).c_str() : "-"),
        (exec_stop_time != INVALID_TIME ? std::to_string(exec_stop_time - base).c_str() : "-"),
        (set_state_time != INVALID_TIME ? std::to_string(set_state_time - base).c_str() : "-"),
        (end_time != INVALID_TIME ? std::to_string(end_time - base).c_str() : "-"),
        (drop_time != INVALID_TIME ? std::to_string(drop_time - base).c_str() : "-"),
        (fail_time != INVALID_TIME ? std::to_string(fail_time - base).c_str() : "-"),
        (join_time != INVALID_TIME ? std::to_string(join_time - base).c_str() : "-"),
        (dedup_time != INVALID_TIME ? std::to_string(dedup_time - base).c_str() : "-"),
        reason.c_str()
      );
    }
};

class PacketStats: public ClonableObject {
  public:
    PacketStats(void): dropped_packets(0), failed_packets(0), generated_packets(0), resend_packets(0), routed_packets(0), passed_packets(0) {};
    virtual ~PacketStats() {};
    unsigned int dropped_packets;
    unsigned int failed_packets;
    unsigned int generated_packets;
    unsigned int resend_packets;
    unsigned int routed_packets;
    unsigned int passed_packets;

    virtual ClonableObject *clone(ObjectCache *c);
};

class Packet: public QueuableEntity, public TimeTrack, public ClonableObject {
    sim_time arrival;
    unsigned int flow_id;
    unsigned int pkt_id;
    unsigned int resend;
    unsigned int total_resend;
    unsigned int potential_delay;
  protected:
    PacketStats *stats;
  public:
    static std::ofstream tf;
    static bool trace_enabled;
    Packet(sim_time t, unsigned int id, PacketStats *s, unsigned int f = 0):  arrival(t), flow_id(f), pkt_id(id), resend(0), total_resend(0), potential_delay(0), stats(s) {
      stats->generated_packets++;
    };
    Packet(Packet *p1, bool count = true):  arrival(p1->arrival), flow_id(p1->flow_id), pkt_id(p1->pkt_id), resend(p1->resend), total_resend(p1->total_resend), potential_delay(p1->potential_delay), stats(p1->stats) {
      if (count) stats->generated_packets++;
    };
    virtual ~Packet(void) {}
    virtual bool operator<(const QueuableEntity &/*other*/) const {
      return true;
    };
    sim_time response_time(sim_time t) {
      return t - arrival;
    }
    bool isEqual(const Packet *p) {
      return (pkt_id == p->pkt_id) && (flow_id == p->flow_id);
    }
    void drop(sim_time time) {
      stats->dropped_packets++;
      setDropTime(time);
      print();
      delete this;
    }
    void fail(sim_time time) {
      stats->failed_packets++;
      setFailTime(time);
      print();
      delete this;
    }
    void dedup(sim_time time) {
      setDedupTime(time);
      print();
      delete this;
    }
    unsigned int getFlowID(void) const {
      return flow_id;
    }
    unsigned int getPktID(void) const {
      return pkt_id;
    }
    unsigned int incResend(void) {
      total_resend++;
      return ++resend;
    }
    void clearResend(void) {
      resend = 0;
    }
    unsigned int getResend(void) {
      return resend;
    }
    unsigned int getTotalResend(void) {
      return total_resend;
    }
    unsigned int getPotentialDelay(void) {
      return potential_delay;
    }
    void setPotentialDelay(unsigned int pd) {
      potential_delay = pd;
    }
    void countResends(void) {
      stats->resend_packets += (resend > 0) ? 1 : 0;
    }
    void countRouted(void) {
      stats->routed_packets++;
    }
    void countPassed(void) {
      stats->passed_packets++;
    }
    virtual void print(void) {
      print("");
    }
    virtual void print(std::string extra) {
      if(trace_enabled == false) {
        return;
      }
      if (arrival_time == INVALID_TIME && stateful_time == INVALID_TIME && get_state_time == INVALID_TIME &&
          queue_time == INVALID_TIME && exec_start_time == INVALID_TIME &&
          drop_time == INVALID_TIME && fail_time == INVALID_TIME) {
        return;
      }
      // If either the name or the subname is empty, the other should have a string. No instance info, since no balanced queue.
      std::string name_subname = (name.empty() ? subname + " " + subname + ".0" : ((subname.empty() ? name + " " + name + ".0" : name + " " + subname)));
      char line[256];
      auto n = snprintf(line, sizeof(line), "## %s %u %u %u ", name_subname.c_str(), flow_id, pkt_id, resend);
      TimeTrack::to_string(line + n, 256 - n - 40);
      auto len = strlen(line);
      if (len > 0 && line[len-1] == '\n') len--;
      if (verbose_enabled(VerboseModules::trace)) {
        if (!extra.empty()) {
          snprintf(line + len, 256 - len, " %p %s\n", (void*)this, extra.c_str());
        } else {
          snprintf(line + len, 256 - len, " %p\n", (void*)this);
        }
      } else {
        if (!extra.empty()) {
          snprintf(line + len, 256 - len, " %s\n", extra.c_str());
        } else {
          snprintf(line + len, 256 - len, "\n");
        }
      }
      tf.write(line, strlen(line));
    }
    
    virtual ClonableObject *clone(ObjectCache *c);
};

class PacketCopy: public Packet {
  public:
    PacketCopy(Packet *p) : Packet(p, false) {}
    virtual ~PacketCopy(void) {}
    virtual ClonableObject *clone(ObjectCache *c);
};
