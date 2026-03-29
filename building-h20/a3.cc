#include <iostream>
#include <thread>
#include <semaphore>
#include <mutex>
#include <functional>

int o_cnt = 0, h_cnt = 0;
std::mutex mtx;

std::counting_semaphore<3> barrier1{0};
std::counting_semaphore<3> barrier2{1};

void oxy_routine(std::function<void(char)> bond) {
  std::unique_lock<std::mutex> lock(mtx);
  o_cnt++;
  
  if (o_cnt == 1 && h_cnt == 2) { // that means oxy thread was last since h_cnt was alraedy 2
    barrier2.acquire();
    barrier1.release();
  }
  lock.unlock();
  barrier1.acquire();
  barrier1.release();

  bond('O');

  lock.lock();
  o_cnt--;
  lock.unlock();
  if (o_cnt == 0 && h_cnt == 0) {
    barrier1.acquire();
    barrier2.release();
  }

  barrier2.acquire();
  barrier2.release();
}

void hyd_routine(std::function<void(char)> bond) {
  std::unique_lock<std::mutex> lock(mtx);
  h_cnt++;
  
  if (o_cnt == 1 && h_cnt == 2) { // that means oxy thread was last since h_cnt was alraedy 2
    barrier2.acquire();
    barrier1.release();
  }
  lock.unlock();
  barrier1.acquire();
  barrier1.release();

  bond('H');

  lock.lock();
  h_cnt--;
  lock.unlock();
  if (o_cnt == 0 && h_cnt == 0) {
    barrier1.acquire();
    barrier2.release();
  }

  barrier2.acquire();
  barrier2.release();

}

int main() {
  auto bond = [](char c) -> void {
    std::cout << c;
  };

  const int molecules = 2;
  std::thread threads[3 * molecules];
  for (int i = 0; i < molecules; i++) {
    threads[3 * i + 0] = std::thread(oxy_routine, bond);
    threads[3 * i + 1] = std::thread(hyd_routine, bond);
    threads[3 * i + 2] = std::thread(hyd_routine, bond);
  }

  for (int i = 0; i < molecules; i++) {
    threads[3 * i + 0].join();
    threads[3 * i + 1].join();
    threads[3 * i + 2].join();
  }

  return 0;
}
