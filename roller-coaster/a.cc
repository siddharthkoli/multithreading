#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <functional>

using namespace std;

class Semaphore {
  int count;
  mutex mtx;
  condition_variable cv;

public:
  Semaphore(int initial) : count(initial) {}

  void acquire() {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [&]{ return count > 0; });
    count--;
  }

  void release() {
    unique_lock<mutex> lock(mtx);
    count++;
    cv.notify_one();
  }

  void release(int n) {
    unique_lock<mutex> lock(mtx);
    count += n;
    for (int i = 0; i < n; i++) {
      cv.notify_one();
    }
  }
};

mutex outputMtx;
mutex mtx;
mutex mtx2;

int C,N;

Semaphore board_queue(0);
Semaphore unboard_queue(0);
Semaphore all_boarded(0);
Semaphore all_unboarded(0);

int board_cnt = 0, unboard_cnt = 0;

void passenger_routine(function<void(int)> board, function<void(int)> unboard, int i) {
  board_queue.acquire();
  
  board(i);

  unique_lock< mutex> lock(mtx);
  board_cnt++;
  if (board_cnt == C) {
    all_boarded.release(C);
    board_cnt = 0;
  }
  lock.unlock();

  unboard_queue.acquire();

  unboard(i);
  unique_lock<mutex> lock2(mtx2);
  unboard_cnt++;
  if (unboard_cnt == C) {
    unboard_cnt = 0;
    all_unboarded.release();
  }
}

void car_routine(function<void()> load, function<void()> run, function<void()> unload) {
  while (true) {
    load();
    board_queue.release(C);
    all_boarded.acquire();

    run();
    unload();

    unboard_queue.release(C);
    all_unboarded.acquire();
  }
}

int main() {

  auto load = []() -> void {
    lock_guard<mutex> lock(outputMtx);
    // if (unloaded)
    //   unloaded = false;
    // loaded = true;
    cout << "Car is loaded." << endl;
    // cv.notify_all();
  };

  auto board = [](int i) -> void {
    lock_guard<mutex> lock(outputMtx);
    cout << "Passenger boarded: " << i << endl;
    // cv.notify_all();
  };

  auto run = [] {
    lock_guard<mutex> lock(outputMtx);
    cout << "Car is running." << endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    cout << "Car has stopped." << endl;
  };

  auto unload = []() -> void { 
    lock_guard<mutex> lock(outputMtx);
    cout << "Car is unloaded." << endl;
  };

  auto unboard = [](int i) -> void {
    lock_guard<mutex> lock(outputMtx);
    cout << "Passenger unboarded: " << i << endl;
  };

  C = 2;
  N = 4;

  vector<thread> threads;
  threads.emplace_back(car_routine, load, run, unload);
  for (int i = 0; i < N; i++) {
    threads.emplace_back(passenger_routine, board, unboard, i);
  }

  for (auto& t: threads) {
    t.join();
  }

  return 0;
}

/* passenger
board_queue.wait();

board();

lock();
boarded++
if (boarded == C):
  all_boarded.signal();
  boarded = 0;

unlock();

unboard_queue.wait();
unboard();

lock();
unboarded++
if (unboarded == C):
  unboarded_cnt = 0;
  all_unboarded.signal();
unlock();



car
load();
board_queue.release(C);

all_boarded.wait();

run();
unload();
unboard.release(C);
all_unboarded.wait(); */
