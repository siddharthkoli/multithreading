#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <functional>

using namespace std;

class CountingSemaphore {
  int count;
  std::mutex mtx;
  std::condition_variable cv;

public:
  CountingSemaphore(int initial) : count(initial) {}

  void acquire() {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [&]{ return count > 0; });
    count--;
  }

  void release() {
    unique_lock<mutex> lock(mtx);
    count++;
    cv.notify_all();
  }

  void release(int n) {
    unique_lock<mutex> lock(mtx);
    count += n;
    for (int i = 0; i < n; i++) {
      cv.notify_one();
    }
  }
};

class Barrier {
  int total;
  int count;

  mutex mtx;
  condition_variable cv;

public:
  Barrier(int total) : total(total), count(0) {}

  void wait() {
    unique_lock<mutex> lock(mtx);
    count++;
    if (count == total) {
      count = 0;
      cv.notify_all();
    } else {
      cv.wait(lock);
    }
  }
};

int hackers = 0, serfs = 0;
CountingSemaphore h_queue(0);
CountingSemaphore s_queue(0);

Barrier barrier(4);

mutex mtx;
mutex outputMtx;

void hacker_routine(function<void(char)> board, function<void(int)> rowBoat, int i) {
  bool isCaptain = false;
  unique_lock<mutex> lock(mtx);
  hackers++;
  if (hackers == 2 && serfs >= 2) {
    h_queue.release(2);
    hackers -= 2;
    s_queue.release(2);
    serfs -= 2;
    isCaptain = true;
  } else if (hackers == 4) {
    h_queue.release(4);
    hackers -= 4;
    isCaptain = true;
  } else {
    lock.unlock();
  }

  h_queue.acquire();

  board('H');
  barrier.wait();

  if (isCaptain) {
    rowBoat(i);
    isCaptain = false;
  }
}

void serf_routine(function<void(char)> board, function<void(int)> rowBoat, int i) {
  bool isCaptain = false;
  unique_lock<mutex> lock(mtx);
  serfs++;
  if (serfs == 2 && hackers >= 2) {
    h_queue.release(2);
    hackers -= 2;
    s_queue.release(2);
    serfs -= 2;
    isCaptain = true;
  } else if (serfs == 4) {
    s_queue.release(4);
    serfs -= 4;
    isCaptain = true;
  } else {
    lock.unlock();
  }

  s_queue.acquire();

  board('S');
  barrier.wait();

  if (isCaptain) {
    rowBoat(i);
    isCaptain = false;
  }
}

int main() {
  auto board = [](char c) -> void {
    lock_guard<mutex> lock(outputMtx);
    cout << c;
  };

  auto rowBoat = [](int i) -> void {
    lock_guard<mutex> lock(outputMtx);
    cout << endl << "Thread " << i << " is rowing the boat." << endl;
  };

  const int n = 2;
  int count = 0;
  vector<thread> threads;
  for (int i = 0; i < n; i++) {
    threads.emplace_back(hacker_routine, board, rowBoat, count++);
    threads.emplace_back(hacker_routine, board, rowBoat, count++);
    threads.emplace_back(serf_routine, board, rowBoat, count++);
    threads.emplace_back(serf_routine, board, rowBoat, count++);
  }

  for (auto& t: threads) {
    t.join();
  }

  return 0;
}
