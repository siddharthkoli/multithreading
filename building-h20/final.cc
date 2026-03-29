#include <iostream>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <functional>
// #include <semaphore>

class Barrier {
  int total;
  int count;
  std::mutex mtx;
  std::condition_variable cv;

public:
  Barrier(int n) : total(n), count(0) {}

  void wait() {
    std::unique_lock<std::mutex> lock(mtx);
    count++;
    if (count == total) {
      count = 0;
      cv.notify_all();
    } else {
      cv.wait(lock);
    }
  }
};

class CountingSemaphore {
  int count;

  std::mutex mtx;
  std::condition_variable cv;

public:
  CountingSemaphore(int initial) : count(initial) {}

  void acquire() {
    std::unique_lock<std::mutex> lock(mtx);
    cv.wait(lock, [&]{ return count > 0; });
    count--;
  }

  void release() {
    std::unique_lock<std::mutex> lock(mtx);
    count++;
    cv.notify_one();
  }

  void release(int n) {
    std::unique_lock<std::mutex> lock(mtx);
    count += n;
    for (int i = 0; i < n; i++) {
      cv.notify_one();
    }
  }
};

int oxy_cnt = 0, hyd_cnt = 0;

std::mutex mtx;
std::mutex outputMtx;

// std::counting_semaphore<100> oxy_queue{0};
// std::counting_semaphore<100> hyd_queue{0};
CountingSemaphore oxy_queue(0);
CountingSemaphore hyd_queue(0);

Barrier barrier(3);

void oxygen(std::function<void(char)> bond) {
  std::unique_lock<std::mutex> lock(mtx);
  oxy_cnt++;

  if (hyd_cnt >= 2) {
    hyd_queue.release(2);
    hyd_cnt -= 2;
    oxy_queue.release();
    oxy_cnt--;
  } else {
    lock.unlock();
  }

  oxy_queue.acquire();
  bond('O');

  barrier.wait();
}

void hydrogen(std::function<void(char)> bond) {
  std::unique_lock<std::mutex> lock(mtx);
  hyd_cnt++;

  if (hyd_cnt == 2 && oxy_cnt >= 1) {
    hyd_queue.release(2);
    hyd_cnt -= 2;
    oxy_queue.release();
    oxy_cnt--;
  } else {
    lock.unlock();
  }

  hyd_queue.acquire();
  bond('H');

  barrier.wait();
}

int main() {
  auto bond = [](char c) -> void {
    std::lock_guard<std::mutex> lock(outputMtx);
    std::cout << c;
  };

  const int molecules = 3;
  std::vector<std::thread> threads;

  for (int i = 0; i < molecules; i++) {
    threads.push_back(std::thread(oxygen, bond));
    threads.push_back(std::thread(hydrogen, bond));
    threads.push_back(std::thread(hydrogen, bond));
  }

  for (auto& t: threads) {
    t.join();
  }
  std::cout << std::endl;

  return 0;
}
