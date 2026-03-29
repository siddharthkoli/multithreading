mtx
sem roomEmpty(1)
readers

------reader_routine-----
mtx.lock
readers++
if readers == 1: // first reader
    roomEmpty.wait
mtx.unlock

read()

mtx.lock
readers--
if readers == 0
    roomEmpty.signal
mtx.unlock

------writer_routine-----
roomEmpty.wait
write()
roomEmpty.signal