/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

class PriorityQueue{
    int size;      
#ifdef NDEBUG
    void ConsistencyCheck(void) { };
#else
    void ConsistencyCheck(void);
#endif

    bool contains(QueuableEntity *e);
  protected:
    QueuableEntity* first;
  public: 
    PriorityQueue(void);
//    void print(void);
    QueuableEntity *popFirst();
//     void remove(QueuableEntity *e);
    virtual int insert(QueuableEntity *e);
    int remove(QueuableEntity *e);
    int getSize(void){return size;};
    QueuableEntity* next(QueuableEntity * e){if (e) return e->next; else return first;}
};

#endif 
