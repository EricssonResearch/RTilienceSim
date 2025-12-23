/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <fstream>
#include <iostream>
#include <cstring>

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
    TimeTrack(): arrival_time(0), get_state_time(0), queue_time(0), exec_start_time(0), exec_stop_time(0), set_state_time(0), end_time(0), drop_time(0), fail_time(0), join_time(0), dedup_time(0), reason("") {};
    void setArrivalTime(sim_time t, std::string name);
    void setStatefulTime(sim_time t, std::string subname);
    void setGetStateTime(sim_time t) {
      get_state_time = t;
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
    virtual void print(void) {}
    virtual void to_string(char *buf, size_t n) {
      sim_time base;

      if (arrival_time == 0) {
        base = stateful_time;
      } else {
        base = arrival_time;
      }
      snprintf(buf, n,
        "%lf %s %s %s %s %s %s %s %s %s %s %s %s\n",
        (double)base,
        (stateful_time ? std::to_string(stateful_time - base).c_str() : "-"),
        (get_state_time ? std::to_string(get_state_time - base).c_str() : "-"),
        (queue_time ? std::to_string(queue_time - base).c_str() : "-"),
        (exec_start_time ? std::to_string(exec_start_time - base).c_str() : "-"),
        (exec_stop_time ? std::to_string(exec_stop_time - base).c_str() : "-"),
        (set_state_time ? std::to_string(set_state_time - base).c_str() : "-"),
        (end_time ? std::to_string(end_time - base).c_str() : "-"),
        (drop_time ? std::to_string(drop_time - base).c_str() : "-"),
        (fail_time ? std::to_string(fail_time - base).c_str() : "-"),
        (join_time ? std::to_string(join_time - base).c_str() : "-"),
        (dedup_time ? std::to_string(dedup_time - base).c_str() : "-"),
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
    ~Packet(void) {
      print();
    }
    virtual bool operator<(const QueuableEntity &/*other*/) const {
      return true;
    };
    sim_time response_time(sim_time t) {
      return t - arrival;
    }
    bool isEqual(const Packet *p) {
      return (pkt_id == p->pkt_id) && (flow_id == p->flow_id);
    }
    void drop(void) {
      stats->dropped_packets++;

      delete this;
    }
    void fail(void) {
      stats->failed_packets++;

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
      if(trace_enabled == false) {
        return;
      }
      if (arrival_time == 0 && stateful_time == 0 && get_state_time == 0 && exec_start_time == 0 && exec_stop_time == 0 && set_state_time == 0) {
        return;
      }
      std::string name_subname = (name.empty() ? subname : ((subname.empty() ? name + ".0" : name + " " + subname)));
      char line[256];
      auto n = snprintf(line, sizeof(line), "## %s %u %u %u ", name_subname.c_str(), flow_id, pkt_id, resend);
      TimeTrack::to_string(line + n, 256 - n);
      tf.write(line, strlen(line));
    }
    
    virtual ClonableObject *clone(ObjectCache *c);
};
