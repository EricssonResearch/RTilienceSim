# Some notes on the simulator's source code

The generic simulation code (event-based simulator engine and implementation
of multiple load-balanced queues) is in the `lib` directory. In particular:

- The `lib/base` directory contains the generic event-based simulation
  engine
  + `priorityqueue.*` implement a double-linked list of "queuable events"
    (classes derived from the `QueuableEntity` class). This is mainly
    used for the event queue. I implemented a custom queue instead of
    using a standard C++ class for performance reasons.
  + `event.hh` contains the definition of the `Event` class used by the
    simulator... Each event can be associated with a "simulation
    object" (something of a class derived from `SimObject`, defined in
    `simobject.hh`). When the event fires, the `action()` virtual method
    of the associated simulation object is invoked.
  + `eventlist.hh` defines the event list used by the simulation engine
    (`EventList` class, derived from `PriorityQueue`). A simulation can
    be set up by instantiating an EventList, inserting one or more
    events in it, and then invoking the `run()` method.
- The simulation runs by:
  + extracting the first event from the event queue
  + updating the current time to the event's time
  + invoking the `doit()` method of the event, which will invoke the
    `action()` method of the "simulation object" associated with the event
     * this can insert other events in the queue, and so on...
  This is repeated until the maximum time (specified as an argument to
  `run()`) is reached. After such time, events are not inserted in the
  EventList anymore and when the list is empty the simulation ends
- The `lib/queue` subdirectory contains the code (based on the event engine
  described above) implementing G/G/1, G/G/m, and similar queues.
  See [the Queue README](docs/queue.md) for a description of the files
  in this subdirectory, and the [classes documentation](docs/classes.md)
  for more details about how the various classes are implemented.
- The `src` subdirectory contains some programs using the
  classes described above. In particular, the interesting one is
  `dag_queues` (simulating a DAG of G/G/1 queues). This program:
  + reads the DAG from a `.dot` file (using utilities from `dag_io.c` -
    this file is written in C because I re-used some previous code :)
    and displays the DAG
  + Then, it allocates `Queue` (and maybe `Join` or `Split`) classes
    for all the nodes - see the `{source,queue,join}_generate()` functions
  + Finally, it starts the simulation with `l.run(t_max)` and prints
    the results collected by the `Sink` node
    + An additional periodic event is used to print the status of the
      simulation during the execution (see the `if (notify)` block)

