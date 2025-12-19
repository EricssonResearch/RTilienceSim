/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class Split: public Node_in {
  private:
    unsigned int size;
    Node_in **next_nodes;
    unsigned int cnt;
  public:
    Split(unsigned int n): size(n), cnt(0)
    {
      next_nodes = new Node_in *[n];
    }
    virtual ~Split() {
      delete[] next_nodes;
    }
    int add(Node_in *n)
    {
      if (cnt == size) {
        return -1;
      }
      next_nodes[cnt++] = n;

      return cnt;
    }
    virtual void arrival(sim_time time, Packet *p);
    virtual ClonableObject *clone(ObjectCache *cache);
};
