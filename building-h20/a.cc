#include <iostream>
#include <thread>
#include <mutex>
#include <semaphore>

std::mutex mtx;
std::counting_semaphore<3> barrier{3};
std::counting_semaphore<100> oxy_queue{0};
std::counting_semaphore<100> hyd_queue{0};

int oxy_cnt = 0, hyd_cnt = 0;

void oxy_routine(std::function<void(char)> bond) {
    std::unique_lock<std::mutex> lock(mtx);
    
    oxy_cnt++;
    if (hyd_cnt >= 2) {
        hyd_queue.release();
        hyd_queue.release();
        hyd_cnt -= 2;

        oxy_queue.release();
        oxy_cnt--;
    } else {
        lock.unlock();
    }

    oxy_queue.acquire();
    bond('O');
    barrier.acquire();
    // lock.unlock();
}

void hyd_routine(std::function<void(char)> bond) {
    std::unique_lock<std::mutex> lock(mtx);

    hyd_cnt++;
    if (hyd_cnt >= 2 && oxy_cnt >= 1) {
        oxy_queue.release();
        oxy_cnt--;

        hyd_queue.release();
        hyd_queue.release();
        hyd_cnt -= 2;
    } else {
        lock.unlock();
    }

    hyd_queue.acquire();
    bond('H');
    barrier.acquire();
}

int main() {
    auto bond = [](char c) -> void {
        std::cout << c;
    };

    const int molecules = 1;
    std::thread threads[molecules * 3];
    for (int i = 0; i < molecules; i++) {
        threads[3 * i] = std::thread(oxy_routine, bond);
        threads[3 * i + 1] = std::thread(hyd_routine, bond);
        threads[3 * i + 2] = std::thread(hyd_routine, bond);
    }
    for (int i = 0; i < molecules; i++) {
        threads[3 * i].join();
        threads[3 * i + 1].join();
        threads[3 * i + 2].join();
    }
    // for (int i = 0; i < molecules; i++) {
        // std::thread(oxy_routine, bond);
        // std::thread(hyd_routine, bond).join();
        // std::thread(hyd_routine, bond).join();
    // }

        // std::thread t_oxy(oxy_routine, bond);
        // std::thread t_hyd_1(hyd_routine, bond);
        // std::thread t_hyd_2(hyd_routine, bond);

        // t_oxy.join();
        // t_hyd_1.join();
        // t_hyd_2.join();



    std::cout << std::endl;
    return 0;
}