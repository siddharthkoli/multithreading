Assume that producers perform the following operations over and over:

Basic producer code
```
1 event = waitForEvent()
2 buffer.add(event)
```

Also, assume that consumers perform the following operations:
Basic consumer code
```
1 event = buffer.get()
2 event.process()
```

• While an item is being added to or removed from the buffer, the buffer is
in an inconsistent state. Therefore, threads must have exclusive access to
the buffer.
• If a consumer thread arrives while the buffer is empty, it blocks until a
producer adds a new item.

As specified above, access to the buffer has to be exclusive, but
waitForEvent and event.process can run concurrently.
Puzzle: Add synchronization statements to the producer and consumer code
to enforce the synchronization constraints.