the Reader-Writer Problem, pertains to any
situation where a data structure, database, or file system is read and modified
by concurrent threads. While the data structure is being written or modified
it is often necessary to bar other threads from reading, in order to prevent a
reader from interrupting a modification in progress and reading inconsistent or
invalid data.
As in the producer-consumer problem, the solution is asymmetric. Readers
and writers execute diﬀerent code before entering the critical section. 

The synchronization constraints are:
1. Any number of readers can be in the critical section simultaneously.
2. Writers must have exclusive access to the critical section.
In other words, a writer cannot enter the critical section while any other
thread (reader or writer) is there, and while the writer is there, no other thread
may enter.