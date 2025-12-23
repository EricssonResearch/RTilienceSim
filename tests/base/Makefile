LINK.o=$(CXX) $(LDFLAGS)
VPATH=../../lib/base

CPPFLAGS+=-include cast.hh
#CPPFLAGS+=-Dsim_time="double"
CPPFLAGS+=-Dsim_time="long long int"
CXXFLAGS+=-Wall -Wextra -pedantic
CXXFLAGS+=-std=c++20
CXXFLAGS+=-g
CFLAGS+=-g

CPPFLAGS+=-I../../lib/base
LDLIBS=-lcgraph

uname_s := $(shell uname -s)
ifeq ($(uname_s), Darwin)
LDFLAGS += -L /opt/homebrew/lib
CFLAGS += -I /opt/homebrew/include
endif

APPS= accountable_test elist_test pevent_test waitstat_test avgstat_test expvar_test pqueue_test distribution_test parse_int_test randomvar_test
all: $(APPS)

pqueue_test: pqueue_test.o priorityqueue.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
elist_test: elist_test.o priorityqueue.o eventlist.o clonableobject.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
pevent_test: pevent_test.o priorityqueue.o eventlist.o periodicevent.o clonableobject.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
waitstat_test: waitstat_test.o stat.o waitobject.o t_student.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
avgstat_test: avgstat_test.o stat.o avgobject.o t_student.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
distribution_test: distribution_test.o distribution.o priorityqueue.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
randomvar_test: randomvar_test.o randomvar.o rand1.o filevar.o clonableobject.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
accountable_test: accountable_test.o accountableentity.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@
expvar_test: expvar_test.o exponentialvar.o randomvar.o rand1.o stat.o t_student.o clonableobject.o
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

clean:
	rm -f *.o
	rm -f $(APPS)

allclean: clean
	rm -f *.d

%.d: %.cc
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MM -MF $@ -MT $*.o $<

-include $(OBJS:.o=.d)

