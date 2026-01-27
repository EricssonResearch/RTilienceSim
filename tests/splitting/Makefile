LINK.o=$(CXX) $(LDFLAGS)
#VPATH=../../lib/base:../../lib/queue
vpath %.o ../../lib/base:../../lib/queue

CPPFLAGS+=-include cast.hh
CPPFLAGS+=-Dsim_time="long long int"
CXXFLAGS+=-Wall -Wextra -pedantic
CXXFLAGS+=-std=c++20
CXXFLAGS+=-g
CFLAGS+=-g

CPPFLAGS+=-I../../lib/base -I../../lib/queue -I../../lib/splitting
LDLIBS=-lcgraph

uname_s := $(shell uname -s)
ifeq ($(uname_s), Darwin)
LDFLAGS += -L /opt/homebrew/lib
CFLAGS += -I /opt/homebrew/include
endif

# Base objects needed for splitting tests
BASE_OBJS = priorityqueue.o eventlist.o clonableobject.o randomvar.o rand1.o \
           exponentialvar.o stat.o t_student.o avgobject.o waitobject.o \
           accountableentity.o sporadicevent.o \
           distribution.o log.o tracer.o txttracer.o

QUEUE_OBJS = packet.o source.o sink.o queue.o packetqueue.o split.o link.o join.o statefulqueue.o \
            synchronizedstate.o common.o flows.o printstate.o \
            queue_splitting.o statefulqueue_splitting.o

SPLIT_OBJS = sinksplitting.o splitting.o statesplitting.o method_dpr.o method_restart.o

B_OBJS=$(patsubst %, ../../lib/base/%, $(BASE_OBJS))
Q_OBJS=$(patsubst %, ../../lib/queue/%, $(QUEUE_OBJS))
X_OBJS=$(patsubst %, ../../lib/splitting/%, $(SPLIT_OBJS))
OBJS=$(B_OBJS) $(Q_OBJS) $(X_OBJS)

APPS=sinksplitting_test splitting_config_test statesplitting_test method_dpr_test splitting_regression_test
all: $(APPS)

sinksplitting_test: sinksplitting_test.o $(B_OBJS) $(Q_OBJS) $(X_OBJS)
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

splitting_config_test: splitting_config_test.o $(B_OBJS) $(Q_OBJS) $(X_OBJS)
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

statesplitting_test: statesplitting_test.o $(B_OBJS) $(Q_OBJS) $(X_OBJS)
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

method_dpr_test: method_dpr_test.o $(B_OBJS) $(Q_OBJS) $(X_OBJS)
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

splitting_regression_test: splitting_regression_test.o $(B_OBJS) $(Q_OBJS) $(X_OBJS)
	$(LINK.o) $(LDFLAGS) $^ $(LDLIBS) -o $@

% : %.cc
% : %.o

% : %.o $(S_OBJS) $(Q_OBJS) $(X_OBJS)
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
	rm -f ../../lib/splitting/*.o
	rm -f ../../lib/splitting/*.d

%.d: %.cc
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MM -MF $@ -MT $*.o $<

-include $(OBJS:.o=.d)
