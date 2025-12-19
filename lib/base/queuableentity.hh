/* Copyright (c) 2024-2025 Ericsson AB				*/
/* Licensed under the MIT License. See LICENSE.txt for details.	*/

#ifndef QENTITY_H
#define QENTITY_H

class QueuableEntity {
    protected:
        long long int priority;
    public:
        QueuableEntity *prev;
        QueuableEntity *next;
	QueuableEntity() : prev(nullptr), next(nullptr) {};
	virtual long long int getPriority(){ return priority; };
        virtual bool operator<(const QueuableEntity &other) const {return this->priority > other.priority;};
        virtual ~QueuableEntity() {};
};
#endif
