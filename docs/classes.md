# The main queue classes

The `Queue` class implements a basic G/G/1 queue, that can be specialized by
derived classes (for example, implementing replication, load balancing,
stateful services, simulating various failure modes, etc...). This class
provides a basic software interface (that is inherited by all the derived
classes):
- The `Queue(RandomVar *c, EventList *l, Node_in *next, unsigned int max = 0)`
  constructor allows specifying a distribution of service times, the next node
  in the DAG (if there are multiple next nodes, a `Split` node must be used),
  and the maximum number of packets that can be queued (the default, `0`,
  means "unlimited"); when a packet arrives and the queue is already full, the
  packet is dropped. The constructor also receives a pointer to the simulator's
  events list as a parameter.
- The `arrival()` method, inherited from the `Node_in` class, can be invoked
  every time that the queue receives a packet. If `arrival()` is invoked when
  no packet is being served, the arrived packet is immediately served (and the
  `arrival()` method of the `next` queue will be invoked when the packet
  service finishes). Oterwise, the packet is queued (or dropped if the queue
  is full)
- The `getActive()` and `getFail()` methods, to read statistics about the
  amount of time spent by the queue serving packets, or the amount of time
  for which the queue has been unavailable due to failures (notice that for
  a basic `Queue` this second time will always be `0`)
- The `setName()` method that can be used to assign a name to the queue (only
  used for tracing/debugging)
- Some other methods used by derived classes to implement advanced
  functionalities

The basic behaviour of the `Queue` class is as follows:
- A protected `Packet *served` field points to the currently served `Packet`
  (it is protected because some of the derived classes might need to access
  it). If `served` is `nullptr`, then no packet is being served and the queue
  is idle
- When `arrival()` is invoked, if the queue is idle (`served` is `nullptr`)
  then `served` is set to point the arrived packet, and the packet is
  immediately served, invoking the protected `serve()` method (not part of
  the public class interface). Otherwise, the packet is queued (but if the
  queue is full the packet is dropped)
- The `serve()` method samples the "execution time" random variable to get
  the service time for this packet, and then notifies the `Executor` that the
  queue's server is ready for execution
- The executor will react by invoking the queue's `dispatch()` method when the
  server can start executing. By default, a `Queue` uses a `DedicatedCore`
  executor that immediately invokes `dispatch()` as soon as the server is
  ready for execution. But the queue's executor can be changed by using the
  `setExecutor()` method
- Some executors might react by negating the possibility to serve the packet;
  hence, instead of invoking the queue's `dispatch()` method they can invoke
  the `discard()` method (notice: `discard()` is an alternative to
  `dispatch()`, hence a packet cannot be discarded after the server has been
  dispatched)
- The `dispatch()` method creates an `end` `Event` that will fire when the
  packet's service will finish (so, `end` will fire at the dispatch time plus
  the packet's service time computed by `serve()`)
- When the `end` event fires, the queue's `action()` method is invoked. This
  method invokes the `arrival()` method for the next node and then selects a
  new packet to be served (invoking `serve()` for it). If the queue is empty,
  it just notifies the `Executor` that the served does not need to execute
  anymore.

The `FailingQueue` class and the old `FailingQueue{1,2,3}` classes extend
`Queue` by implementing failures. They work by redefining some of the class
virtual methods, and invoking the `Queue` methods only when packets are not
subject to failures.
For example:

- `FailingQueue1` redefines the `arrival()` method, invoking
  `Queue::arrival()` only if there is no failure

- `FailingQueue2` is more complex and needs to define some `fail` and `recover`
  events (hence, it also redefines `action()`)

- In `FailingQueue3` failures happen when the server has finished processing a
  packet, hence this class redefines the `action()` method (invoked when the
  `end` event fires)

The `FailingQueue` class implements all the functionalities of `FailingQueue1`,
`FailingQueue2`, and `FailingQueue3` in a single class (and is the class
currently used by the `dag_queues` simulation program; the other classes mainly
exist for historical reasons).

The `Split` class is used to implement forks in the DAG structure. Hence,
it derives from the `Node_in` class (because must be seen as a "next node"
by the queue before the fork), but does not derive from the `Node_out` class
(because it must have multiple `next` pointers, and not only one).
This class has a private `next_nodes` array (populated through a public
`add()` method) and the `arrival()` virtual method sends a copy of the
incoming packets to all the nodes pointed in this array. This requires
creating some copies of the incoming packet using the copy constructor
of the `Packet` class.

The `Join` class is used to merge multiple DAGs branches. It derives
from the `Node_out` class, because it needs a `next` pointer to the next
node in the DAG, but does not derive from the `Node_in` class, because
it needs to implement multiple `arrival()` methods (one for each merged
branch) and not only a single `arrival()` method as done by the `Node_in`
class. To address this issue, the `Join` class contains a private array of
`JoinIn` pointer to `JoinIn`, which derives from `Node_in`. The arrival
method of the `JoinIn` class invokes the `internal_arrival()` method of the
`Join` class, passing a pointer to the input branch as a parameter (in this
way, `Join` can know from which branch the packet is arriving). The `JoinIn`
class also keeps track of the packets arrived but not yet forwarded by the
`Join` class (because before forwarding a packet to `next`, the `Join`
`internal_arrival()` method waits for a copy of the packet to be arrived on
each input branch). In particular, if `internal_arrival()` returns `false`,
the `JoinIn` stores the packet in a waiting queue. In case of multiple
failures, this queue risks to increase too much; hence, the `arrival()`
method performs some periodic garbage collection on this queue (see
`PktQueue::do_gc()` and how it is invoked by the `arrival()` method of
the `JoinIn` class).

The `ReplicatedQueue` class implements a primary/backup model: it contains
two sub-queues (a primary one and a backup one), which are implemented by a
class derived from `Queue` (can be ``standard`` G/G/1 queues or instances
of other queue classes such as `FailingQueue`). The ``arrival()`` method
forwards the packet to the primary queue, and sends them to the secondary
one depending on the replication strategy (for ``critical`` nodes, packets
are immediately duplicated and sent to both the primary and secondary queue,
otherwise they are sent to the secondary after a timeout).
The `Collector` class is used to collect the packets processed by the two
sub-queues and remove duplicates; multiple implementations (`Collector`,
`Collector1`, and `Collector2`) are provided, and they differ in the policy
used to store the processed packets in the collector.

The `BalancedQueue` class is an extension of the `ReplicatedQueue` class
that can contain more than two sub-queues and can use different load-balancing
strategies (Round-Robin, Sticky and Semi-Sticky).

The `StatefulQueue` class simulates some blocking times caused by state
handling. In particular, when the queue starts processing a packet, it
tries to get a state from a `State` class (which can have multiple
implementations: `SynchronizedState`, `RemoteState`, etc...). The packet
will be actually processed only after a delay, caused by the `State` class
(if the state is not available, the packet will be dropped). After the
packet has been processed, the state will be updated, causing additional
delay.
