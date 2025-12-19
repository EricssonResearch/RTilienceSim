/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <cstdlib>
#include <cassert>

#include "queuableentity.hh"
#include "priorityqueue.hh"

#ifndef NDEBUG
void PriorityQueue::ConsistencyCheck(void)
{
  QueuableEntity *temp;

  temp = first;
  while(temp) {
    assert(temp->next != temp);
    if (temp->next) assert((temp->next)->prev == temp);
    temp = temp->next;
  }
}

bool PriorityQueue::contains(QueuableEntity * e)
{
  QueuableEntity *temp;

  ConsistencyCheck();
  temp = first;
  while (temp != NULL) {
    if (temp == e) return true;
    temp = temp->next;
  }
  ConsistencyCheck();

  return false;
}
#endif

PriorityQueue::PriorityQueue(void)
{
  first = NULL;
  size = 0;
}

QueuableEntity* PriorityQueue::popFirst(void)
{
  QueuableEntity* res = first;

  ConsistencyCheck();
  if (res) {
    first = res->next;
    if (first) first->prev = NULL;
    size--;
  }
  ConsistencyCheck();

  return res;
}

int PriorityQueue::remove(QueuableEntity * en)
{

  ConsistencyCheck();
#if 0
  if (en == first) {
    first = first->next;
  } else {
    QueuableEntity *temp, *prev;

    temp = first;
    prev = NULL;
    while(temp && (temp != en)) {
      prev = temp;
      temp = temp->next;
    }
    ConsistencyCheck();
    if (temp == NULL) {
      return 0;
    }

    prev->next = temp->next;
  }
#else
  if ((en->prev == nullptr) && (en != first)) return 0;
  if (en->prev) {
    (en->prev)->next = en->next;
  } else {
    first = en->next;
  }
  if (en->next) {
    (en->next)->prev = en->prev;
  }
#endif
  size--;
  en->prev = en->next = nullptr;
  ConsistencyCheck();

  return 1;
}

int PriorityQueue::insert(QueuableEntity * en)
{
  QueuableEntity *temp, *prev;                 

  assert(!contains(en));
  ConsistencyCheck();
  temp = first;
  prev = NULL;
  while(temp && (*temp < *en)) {
    prev = temp;
    temp = temp->next;
  }
  ConsistencyCheck();

  if(temp == first) {
    en->next = first;
    en->prev = NULL;
    if (en->next) (en->next)->prev = en;
    first = en;
  } else {
    prev->next = en;
    en->prev   = prev;
    en->next = temp;
    if (temp) temp->prev = en;
  }
  size++;
  ConsistencyCheck();

  return 0;
}

#if 0
void PriorityQueue::remove(QueuableEntity * e)
{
    if (contains(e)){
        QueuableEntity *temp;

        if (e->getId() == element->getId()) {
            temp = element;
            element=element->next();
   //delete temp;
        } else { 
            int i=0;

            temp=element;
            while (i < size - 1) {
                if (temp->next()->getId() == e->getId()) break;
                temp=temp->next();
                i++;
            }
            if (temp == NULL) return;
            temp->next = temp->next->next();
  //delete e;
        }
        size--;
    }
}

void PriorityQueue::print(void)
{
  QueuableEntity *curr = first;
  int i = 0;

  std::cout << "LIST " << std::endl;
  while (curr!=NULL){
    std::cout << curr->getPriority() << std::endl;
    curr=curr->next;
    i++;
  }
  std::cout << std::endl;
}

#endif

