/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <string>
#include <sstream>
#include <iomanip>

class Source: public SimObject, public ClonableObject, public Node_out {
    static unsigned int flows;
    static PacketStats *static_stats;
    PacketStats *stats;
    unsigned long int cnt;
    SporadicEvent *arrival;
    unsigned int flow_id;
    EventList *eventlist;
    Packet *prev_packet;
    bool prev_packet_updated = true;
  public:
    Source(RandomVar *interarrival, EventList *l, Node_in *next, long long offset = 0): Node_out(next), cnt(0), eventlist(l), prev_packet(nullptr) {
      arrival = new SporadicEvent(offset, interarrival, l);
      arrival->setObject(this);
      if (interarrival) flow_id = flows++;
      if (static_stats == nullptr) {
        static_stats = new PacketStats;
      }
      stats = static_stats;
    };
    virtual ~Source() {
      eventlist->remove(arrival);
      delete arrival;
    }
    void delete_stats() {
      delete stats;
    }
    virtual void action(sim_time time, Event *e) {
      if (e == arrival) {
        Packet *p = new Packet(time, cnt++, stats, flow_id);
        prev_packet = p;
        prev_packet_updated = false;
        next_node->arrival(time, p);
      } else {
        abort();
      }
    }
    unsigned long int getPackets(void) {
      return cnt;
    }
    bool getPreviousPacketUpdated(void) {
      return prev_packet_updated;
    }
    void setPreviousPacketUpdated(void) {
      prev_packet_updated = true;
    }
    Packet *getPreviousSentPacket(void) {
      return prev_packet;
    }
    unsigned int getFlowID() {
      return flow_id;
    }

    std::string to_string(void) {
      std::stringstream str;
      auto *ia = arrival->getInterarrival();
      str << "PMF: 50%: " << std::fixed << std::setprecision(2) << ia->percentile_prob(0.5) << " 90%:" << ia->percentile_prob(0.9) << " 99%:" << ia->percentile_prob(0.99) << " 99.9%:" << ia->percentile_prob(0.999) << std::endl;
      return str.str();
    }
    virtual ClonableObject *clone(ObjectCache *cache);

    unsigned int getGeneratedPackets(void) {
      return stats->generated_packets;
    }
    unsigned int getDroppedPackets(void) {
      return stats->dropped_packets;
    }
    unsigned int getFailedPackets(void) {
      return stats->failed_packets;
    }
    unsigned int getResendsPackets(void) {
      return stats->resend_packets;
    }
    unsigned int getPassedPackets(void) {
      return stats->passed_packets;
    }
    unsigned int getRoutedPackets(void) {
      return stats->routed_packets;
    }
};
