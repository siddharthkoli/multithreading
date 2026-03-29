#include <iostream>
#include <semaphore>
#include <thread>
#include <functional>
#include <atomic>

std::counting_semaphore<2> hyd_sem{0};
std::binary_semaphore oxy_sem{0};

std::atomic<int> hyd_cnt{2};

void oxy_routine(std::function<void(char)> bond) {
  oxy_sem.acquire();
  bond('O');

  hyd_sem.release();
  hyd_sem.release();
}

void hyd_routine(std::function<void(char)> bond) {
  hyd_sem.acquire();
  hyd_cnt--;

  if (hyd_cnt.load() == 0) {
    oxy_sem.release();
    hyd_cnt += 2;
  }

  bond('H');
}

int main() {
    auto bond = [](char c) -> void {
        std::cout << c;
    };

    const int molecules = 1;
    std::thread threads[molecules];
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

    return 0;
}
