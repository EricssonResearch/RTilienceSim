/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <map>

class RemoteState: public State {
    unsigned int cached;                              // != 0 if using cache (2 == statistical cache)
    bool warmed;                                      // true if the cache is initially warmed
    unsigned int miss_rate;                           // simulate cache miss for every miss_rate request
    bool read_through;                                // use read through
    bool write_through;                               // use write through
    RandomVar *get_cache_delay;                       // delay when data in cache
    RandomVar *get_backend_delay;                     // delay when reading from backend
    RandomVar *set_cache_delay;                       // delay when writing to cache
    RandomVar *set_backend_delay;                     // delay when writing to backend
    unsigned int ttl;                                 // time to live for cache items
    bool state_fail;                                  // true if state fails together with queue
    bool working;                                     // true when queue is working
    std::map<unsigned int, unsigned int> misses;      // map with per flow last cache miss
    std::map<unsigned int, unsigned int> evictions;   // map with per flow last eviction
    std::map<unsigned int, unsigned int> local;
    EventList *event_list;
  public:
    RemoteState(EventList *l, std::string n=""): State(n), event_list(l)
    {
        cached = false;
        warmed = false;
        miss_rate = 0;
        read_through = false;
        write_through = false;
        get_cache_delay = new Delta(0);
        get_backend_delay = new Delta(0);
        set_cache_delay = new Delta(0);
        set_backend_delay = new Delta(0);
        ttl = 0;
        state_fail = false;
        working = true;
    };
    virtual ~RemoteState()
    {
      delete get_cache_delay;
      delete set_cache_delay;
      delete get_backend_delay;
      delete set_backend_delay;
    }
    virtual int requestState(sim_time time, Packet *p);
    virtual int getState(sim_time time, Packet *p, SimObject *e);
    virtual int setState(sim_time time, Packet *p, SimObject *e);
    virtual void print(void) {
      char get_cache_delay_buff[32] = {0};
      char get_backend_delay_buff[32] = {0};
      char set_cache_delay_buff[32] = {0};
      char set_backend_delay_buff[32] = {0};

      get_cache_delay->dump(get_cache_delay_buff);
      set_cache_delay->dump(set_cache_delay_buff);
      get_backend_delay->dump(get_backend_delay_buff);
      set_backend_delay->dump(set_backend_delay_buff);
      std::cout << " cached: " << (cached ? "true" : "false") << " warmed: " << (warmed ? "true" : "false") <<
        " miss_rate: " << miss_rate << " read_through: " << (read_through ? "true" : "false") << " write_through: " << (write_through ? "true" : "false") <<
        " get_cache_delay: " << get_cache_delay_buff << " get_backend_delay: " << get_backend_delay_buff << " set_cache_delay: " << set_cache_delay_buff <<
        " set_backend_delay: " << set_backend_delay_buff << " ttl: " << ttl << " state_fail: " << (state_fail ? "true" : "false");
    }

    // set functions
    void setCached(unsigned int val);
    void setWarmed(bool val);
    void setMissRate(unsigned int val);
    void setReadThrough(bool val);
    void setWriteThrough(bool val);
    void setGetCacheDelay(RandomVar *val);
    void setGetBackendDelay(RandomVar *val);
    void setSetCacheDelay(RandomVar *val);
    void setSetBackendDelay(RandomVar *val);
    void setTTL(unsigned val);
    void set_state_fail(bool f) {state_fail = f;}
    void fail_status(sim_time time, int status, Packet *p);
    virtual void update_pull_state(sim_time, Packet *) {abort();}

    virtual ClonableObject *clone(ObjectCache *cache);
};
