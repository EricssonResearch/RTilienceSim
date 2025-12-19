## The `queue` library of classes

The `lib/queue` directory contains the implementation of some classes
implementing various models of queues based on the generic simulation engine
(see the [source](docs/source.md) file).

In particular, some important files are:

+ `queue.*` contain the definitions of the `Node_in`, `Node_out`,
  and `Queue` classes

  * The DAG's nodes can derive from the `Node_in` class, if they have
    inputs, and from the `Node_out` class, if they have outputs.
    `Node_in` has a virtual `arrival()` method, invoked when a
    new packet arrives to the node, and `Node_out` has a `next`
    pointer to a `Node_in` object, so that when the node finishes
    processing a packet it can invoke the `arrival()` method of the
    `next` `Node_in`.

  * The `Queue` class derives from both `Node_in` and `Node_out`, since
    a queue has at least an input (must provide an `arrival()` method
    to receive packets) and an output (must know who is the `next` node
    in the DAG)

+ `source.*` contain the definition of the `Source` class (generating
  packets)

+ `sink.*` contain the definition of the `Sink` class (can be used as a
  last node of a DAG, to collect statistics)

  * The `Sink` class derives only from `Node_in` (it has input links,
    but not output links) and the `Source` class derives from `Node_out`.

+ `packet.hh` contains the definition of the `Packet` class, modelling
  a packet that traverses the DAG. Each packet is identified by a flow ID
  and a packet ID (set when the packet is created, and never changed); it
  is also characterized by an arrival time (the time when the packet entered
  the DAG). In some situations it is necessary to create a copy of a packet
  (for example, when sending a retry, when the DAG forks, etc...); for this
  reason, the `Packet` class provides a copy constructor.

+ `packetqueue.*` contain the definition of the `PktQueue` class, used
  (for example) to queue the packets to be served

+ `split.*` and `join.*` contain the definition of the `Split` and
  `Join` classes, used when the DAG has a fork (creates N-1 copies of
  the packet, using the copy constructor) and send the original packet and
  all the copies to the N outputs) or a join (receives packets from M inputs;
  each packet is queued until a copy of it is received on all the
  inputs; at this point, all the copies but one are deleted, and the
  remaining copy is sent to the output)

+ The `failingqueue.hh` header contains the definition (and implementation)
  of the `FailingQueue` class, modelling queues that can fail in different
  ways. This is a mix of the `FailingQueue1`, `FailingQueue2`, and
  `FailingQueue3` classes (see `failingqueue{1,2,3}.hh`).
  All these classes are derived from the `Queue` class.
  `FailingQueue1` models network failures: every time a new packet arrives
                  to the queue, it is served only with probability `pfail`
                  (specified as a parameter of the queue constructure).
                  Packet failure is implemented in the `arrival()` method.
  `FailingQueue2` models failures in the server running the queue. The server
                  works correctly for an amount of time distributed according
                  to a geometric distribution with failure probability pfail,
                  and then returns to be working after an amount of time
                  distributed according to a geometric distribution with
                  healing probability pheal (pfail and pheal are parameters
                  of the queue constructor). An event is used to trigger
                  failures and healings, that are hence implemented in the
                  `action()` method.
  `FailingQueue3` is similar to `FailingQueue1`, but in case of failure the
                  packet is discarded after the queue served it (not before);
                  hence, packet failure is implemented in the `action()`
                  method which is invoked when the service of a packet finishes.

+ `replicatedqueue.*` contain the `ReplicatedQueue` class, derived from
  `Queue` and hence implementing the `Queue` software interface. This class
  contains references to two queues (instances of the `Queue` class or of
  a class deriving from it) and forwards all packets to the first instance;
  the second instance is used to tollerate failures of the first one (various
  policies are implemented: send all packets to both instances, send packets
  to the second instance only after a timeout, or send packets to the second
  instance when a partial deadline - computed based on the packet arrival
  time - is reached). A `Collector` class (derived from `Node_in` and
  `Node_out`) is used to make sure that only one of the two replicas is
  forwarded to the next node in the DAG. In particular, the replicated queue's
  collector is seen as "next node" by the two queue instances contained in the
  replicated queue.

+ `balancedqueues.*` contain the definition and implementation of the
  `BalancedQueue` class, which can be seen as an extension of the
  `ReplicatedQueue` class (althogh `BalancedQueue` derives from `Queue`).
  It contains multiple references to instances of the `Queue` class (or
  a class deriving from `Queue`) and performs some load balancing of the
  incoming packets on such queues, using a Round-Robin or a sticky algorithm
  (additional algorithms can be implemented in the future). This load
  balancing is implemented in the `arrival()` method, that forwards the
  packets to one of the internal queues. Like `ReplicatedQueue`,
  `BalancedQueue` supports fault tollerance through timeouts, partial
  deadlines, or static duplication of the incoming packets (again, see
  the `arrival()` and `action()` methods). Finally, the internal queues
  send their output packets to a `Collector`, as for the `ReplicatedQueue`
  class.

+ `schedulableexecutor.*` contain the implementation of the
  `SchedulableExecutor` class, deriving from `Executor`; this class can
  be used to interface a queue with a CPU scheduling simulator (see the
  detailed description of the `Queue` class, and its `dispatch()` and
  `preempt()` methods in particular.

+ `statefulqueue.*` contain the implementation of the `StatefulQueue` class,
  deriving from the `Queue` class (and hence implementing the queue
  interface). This queue models stateful services, that need some kind of
  state to process a packet (hence, the server will not execute until the
  state is available); this feature is implemented through a custom executor,
  the `StatefulExecutor` (deriving from the `Executor` class). The `State`
  class is used to handle the state availability (the simplest example of
  state, the `DummyState` implemented in `dummystate.*` just introduces
  a fixed delay)

+ `synchronizedstate.*` implement `SynchronizedState`, a more advanced
  state model for `StatefulQueue`. The `SynchronizedState`has a member
  variable `SynchronizedState::statesync` of type `StateSync` or more 
  specific `StateSyncDist`, which is shared between the instances. 
  This class uses the push and pull methods of the `StateSync` class to
  synchronize state between the instances by using `StateSyncEvent` events
  handled by the `action`method in the `StateSyncDist` class.

+ `multiserverqueue.*` implement a G/G/m queue, with one single queue
  and multiple servers (while a `BalancedQueue` uses a queue per server,
  acting as a load balancer)

+ `failingmultiserverqueue.*` implement a failure model similar to
  `FailingQueue2` for `MultiServerQueue`
