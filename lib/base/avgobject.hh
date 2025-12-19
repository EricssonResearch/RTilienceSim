/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class AvgObject : virtual public StatObject {
  private:
    long long int cnt;
  public:
    AvgObject(void) {cnt = 0;};
    int inc(void);
    int reset(void);
};

