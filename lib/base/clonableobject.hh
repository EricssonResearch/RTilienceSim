/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <map>
#include <cassert>

class EventList;		//FIXME: Check if this can be avoided...
class ClonableObject;

class ObjectCache {
    std::map<ClonableObject *, ClonableObject *> cache;
    EventList *el;
  public:
    ObjectCache(EventList *e): el(e) {};
    ClonableObject *clone(ClonableObject *o);
    ClonableObject *get_clone(ClonableObject *o) {
      if (o == nullptr) return nullptr;
      assert(cache.find(o) != cache.end());
      return cache[o];
    }
    EventList *get_eventlist() {return el;}
    void insert(ClonableObject *o, ClonableObject *o1);
    //SimObject *getObject(Simobject *o);
};

class ClonableObject
{
  public:
    virtual ClonableObject *clone(ObjectCache *c) = 0;
};

