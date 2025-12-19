/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#include <iostream>
#include <cstdlib>

#include "accountableentity.hh"

class TestClass : public AccountableEntity {
  private:
    const char *name;
  public:
    TestClass(const char *n): name(n) {};
    void print(void) {
      TestClass *p;

      p = static_cast<TestClass *>(first);
      while(p) {
        std::cout << p->name << std::endl;
        p = static_cast<TestClass *>(p->nextp);
      }
    }
};

int main()
{
  TestClass t1("C1");
  TestClass t2("C2");
  TestClass t3("C3");
  TestClass t4("C4");
  TestClass t5("C5");

  t5.print();
  t4.print();

  return 0;
}
