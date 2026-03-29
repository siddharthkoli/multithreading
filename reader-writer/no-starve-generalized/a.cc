mtx mtx
sem roomEmpty(1)
sem turnstile(1)

readers = 0

---reader---
turnstile.wait
turnstile.signal

mtx.lock
readers++
if readers == 1:
    roomEMpty.wait
mtx.unlock

read()

mtx.lock
readers--
if readers == 0:
    roomEmpty.signal
mtx.unlock

---writer---
turnstile.wait
roomEmpty.wait
write() 
turnstile.signal

roomEmpty.signal