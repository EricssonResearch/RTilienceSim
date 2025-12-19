/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class ValueLog: public Log, public ValObject {
  public:
    ValueLog(const char *fname): Log(fname) {}
};

