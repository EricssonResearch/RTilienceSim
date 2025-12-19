/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>

#include "queuableentity.hh"
#include "priorityqueue.hh"

class TestEntity: public QueuableEntity {
  public:
    int value;
    TestEntity(int p, int v) {priority = p; value = v;};
};

bool print_element(QueuableEntity *p, void *)
{
  std::cout << p->getPriority() << std::endl;

  return true;
}

void print(PriorityQueue &)
{
  std::cout << "LIST " << std::endl;
//  q.process(print_element, NULL);
  std::cout << std::endl;
}

int main()
{
  TestEntity *p;
  PriorityQueue q;
  
  p = new TestEntity(1, 5);
  q.insert(p);
  std::cout << "List after inserting (1, 5): ";
  print(q);

  p = dynamic_cast<TestEntity *>(q.popFirst());
  if (p) {
    std::cout << "Extracted " << p->value << "\n";
    delete p;
  } else {
    std::cout << "Nothing to extract\n";
  }
  p = dynamic_cast<TestEntity *>(q.popFirst());
  if (p) {
    std::cout << "Extracted " << p->value << "\n";
  } else {
    std::cout << "Nothing to extract\n";
  }

  p = new TestEntity(10, 6);
  q.insert(p);
  std::cout << "List after inserting (10, 6): ";
  print(q);

  p = new TestEntity(7, 7);
  q.insert(p);
  std::cout << "List after inserting (7, 7): ";
  print(q);

  p = dynamic_cast<TestEntity *>(q.popFirst());
  if (p) {
    std::cout << "Extracted " << p->value << "\n";
    delete p;
  } else {
    std::cout << "Nothing to extract\n";
  }
  p = dynamic_cast<TestEntity *>(q.popFirst());
  if (p) {
    std::cout << "Extracted " << p->value << "\n";
    delete p;
  } else {
    std::cout << "Nothing to extract\n";
  }

  return 0;
}
