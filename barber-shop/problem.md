The Sleeping Barber Problem is a classic process synchronization problem that demonstrates how to manage concurrent processes. It models a barbershop scenario with a barber chair and a waiting room, where synchronization mechanisms like semaphores are used to manage access. The rules ensure that only one customer occupies the barber chair at a time, the barber works whenever a customer is present, and sleeps when no customers are waiting.

1. One barber, one barber chair, and N waiting chairs.
2. If no customer, the barber sleeps in his chair.
3. A customer who arrives:

Wakes the barber if he is sleeping.
Waits if there are free chairs.
Leaves if no chairs are available.
The challenge is to safely synchronize customers and the barber so that:

Only one customer is in the barber’s chair at a time.
Customers either wait or leave when seats are full.
The barber works when customers are available and sleeps otherwise.