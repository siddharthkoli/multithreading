#include <iostream>
#include <mutex>
#include <condition_variable>

class Barrier {
  int count;
  int total
  std::mutex mtx;
  std::condition_variable cv;

public:
  Barrier(int total) : count(0), total(total) {

  }

  void wait() {
    std::lock_guard<std::mutex> lock(mtx);
    count++;
    if (count == total) {
      count = 0;
      cv.notify_all();
    } else {
      cv.wait();
    }
    count = 0;
  }
};
