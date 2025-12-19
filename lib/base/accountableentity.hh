/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

class AccountableEntity {
  protected:
    static AccountableEntity *first;
    AccountableEntity *nextp;
  public:
    AccountableEntity(void) {
      nextp  = first;
      first = this;
    }
};
