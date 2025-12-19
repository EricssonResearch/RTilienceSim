/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cassert>

#include "clonableobject.hh"

ClonableObject *ObjectCache::clone(ClonableObject *o)
{
  std::map<ClonableObject *, ClonableObject *>::iterator i = cache.find(o);
  ClonableObject *res;


  if (o == nullptr) return nullptr;
  if (i == cache.end()) {
    res = o->clone(this);
  } else {
    res = i->second;
  }

  return res;
}

void ObjectCache::insert(ClonableObject *o, ClonableObject *o1)
{
  //std::map<ClonableObject *, ClonableObject *>::iterator i = cache.find(o);

  assert(cache.find(o) == cache.end());
  cache[o] = o1;
}
