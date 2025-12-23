Example:
./dag_ftrtc -s config_files/test_scheduled.cfg config_files/test_complex.dot config_files/client.txt 
schedules every queue on a dedicated worker node with 1 single server...
The results must be identical to the example without scheduling:
./dag_ftrtc config_files/test_complex.dot config_files/client.txt 

"-s config_files/t1.txt" schedules multiple queues on the same worker node,
and "t2.txt" show how to set the queues' priorities.


There are still some open issues:
- The test program is based on "dag_ftrtc", which does not support reproducible
  random numbers (the internal random numbers generator) yet... This is an
  issue for regression testing, but can be easily fixed
- There is still a memory leak:
=================================================================
==49840==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 272 byte(s) in 1 object(s) allocated from:
    #0 0x72cdad16219b in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:86
    #1 0x574c55d15dcb in Source::action(long long, Event*) ../../lib/queue/source.hh:35
    #2 0x574c55ceaf27 in Event::doit() ../../lib/base/event.hh:14
    #3 0x574c55d6ab63 in SporadicEvent::doit() ../../lib/base/sporadicevent.cc:22
    #4 0x574c55d5b9e8 in run_conditionally<EventList::run(long long int)::<lambda()> > ../../lib/base/eventlist.hh:40
    #5 0x574c55d5b319 in EventList::run(long long) ../../lib/base/eventlist.cc:24
    #6 0x574c55cc9f17 in main /home/luca/Src/Research/Ericsson/RTilienceSim/tests/scheduling/dag_ftrtc.cc:381
    #7 0x72cdaca43574 in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58
    #8 0x72cdaca43627 in __libc_start_main_impl ../csu/libc-start.c:360
    #9 0x574c55cc6134 in _start (/home/luca/Src/Research/Ericsson/RTilienceSim/tests/scheduling/dag_ftrtc+0x17134) (BuildId: 0b286750ebe0c11c619bea0a9b561b5898fdfcdd)

SUMMARY: AddressSanitizer: 272 byte(s) leaked in 1 allocation(s).
  This seems to be related to an "in-flight" packet which is
  not freed. Should be better investigated.
