LINK.o=$(CXX) $(LDFLAGS)
#VPATH=../../lib/base:../../lib/queue
vpath %.o ../../lib/base:../../lib/queue

CPPFLAGS+=-include cast.hh
#CPPFLAGS+=-Dsim_time="double"
CPPFLAGS+=-Dsim_time="long long int"
CXXFLAGS+=-Wall -Wextra -pedantic
CXXFLAGS+=-std=c++20
CXXFLAGS+=-g
CFLAGS+=-g

CPPFLAGS+=-I../../lib/base -I../../lib/queue
LDLIBS=-lcgraph

SIM_OBJS=accountableentity.o eventlist.o periodicevent.o clonableobject.o stat.o \
     avgobject.o exponentialvar.o poissonvar.o tracer.o     \
     deadlinestat.o filevar.o priorityqueue.o txttracer.o   \
     detvar.o limitstat.o randomvar.o uniformvar.o          \
     log.o distribution.o normalvar.o sporadicevent.o waitobject.o
SIM_OBJS+=t_student.o rand1.o
QUEUE_OBJS+=join.o packetqueue.o queue.o replicatedqueue.o failingqueue.o failingqueue1.o failingqueue2.o failingqueue3.o source.o sink.o split.o link.o packet.o multiserverqueue.o balancedqueues.o flows.o failingmultiserverqueue.o
QUEUE_OBJS+=statefulqueue.o dummystate.o diststate.o synchronizedstate.o remotestate.o
QUEUE_OBJS+=statefulqueue_splitting.o failingqueue_splitting.o balancedqueues_splitting.o queue_splitting.o 
QUEUE_OBJS+=printstate.o common.o
S_OBJS=$(patsubst %, ../../lib/base/%, $(SIM_OBJS))
Q_OBJS=$(patsubst %, ../../lib/queue/%, $(QUEUE_OBJS))
OBJS=$(S_OBJS) $(Q_OBJS)
OBJS+=single.o tandem.o replicatest.o balancetest.o

uname_s := $(shell uname -s)
ifeq ($(uname_s), Darwin)
LDFLAGS += -L /opt/homebrew/lib
CFLAGS += -I /opt/homebrew/include
endif

APPS=single single_restart tandem tandem_restart replicatest balancetest balancetest_restart

all: $(APPS)

% : %.cc
% : %.o

% : %.o $(S_OBJS) $(Q_OBJS)
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

release:
	$(MAKE) all CXXFLAGS="$(CXXFLAGS) -O3 -DNDEBUG -DUNSAFE_CAST=FastPlease"

clean:
	rm -f *.o
	rm -f $(APPS)

allclean: clean
	rm -f *.d
	rm -f ../../lib/queue/*.o
	rm -f ../../lib/queue/*.d
	rm -f ../../lib/base/*.o
	rm -f ../../lib/base/*.d

%.d: %.cc
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MM -MF $@ -MT $*.o $<

-include $(OBJS:.o=.d)

