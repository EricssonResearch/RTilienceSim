/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef EVENT_H
#define EVENT_H

class Event: public QueuableEntity, public ClonableObject
{
  protected:
    SimObject* obj;
    sim_time time;
  public:
    Event(sim_time t, int p = 50) {obj = nullptr; time = t; priority = p;};
    virtual int doit(void) {if (obj) obj->action(time, this); return 1;};
    sim_time getTime() {return time;};
    virtual bool operator<(const QueuableEntity &other) const {
      if (this->time < CAST(other, const Event &).time) {
        return true;
      }
      if (this->time == CAST(other, const Event &).time) {
        return (this->priority > CAST(other, const Event &).priority);
      }
      return false;
    };
    void setObject(SimObject *o) {obj = o;};
#if 0
    void computeId();
    int getId() {return id;};
    void setTime(int t) {time=t;};
    virtual const char* getType()=0;
#endif
    virtual ~Event(){};
    virtual ClonableObject *clone(ObjectCache *cache)
    {
      Event *res = new Event(time, priority);
      ClonableObject *o = DCAST(obj, ClonableObject *);

      cache->insert(this, res);
      res->obj = DCAST(cache->clone(o), SimObject *);

      return res;
    };
};
#endif
