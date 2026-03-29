#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>

using namespace std;

std::mutex mtx;
condition_variable cv;

const size_t BUFFER_SIZE = 5;
std::queue<int> q;

void producer(int i) {
  while (true) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [&]{ return q.size() < BUFFER_SIZE; });
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    q.push(i);
    cout << "Pushed " << i << endl;
    cv.notify_all();
  }
}

void consumer(int i) {
  while (true) {
    unique_lock<mutex> lock(mtx);
    cv.wait(lock, [&]{ return !q.empty(); });
    int top = q.front(); q.pop();
    cout << "Consumer " << i << " popped " << top << endl;
    cv.notify_all();
  }
}

int main() {
  int p_cnt = 5, c_cnt = 2;
  vector<thread> threads;
  for (int i = 0; i < p_cnt; i++) {
    threads.emplace_back(producer, i);
  }
  for (int i = 0; i < c_cnt; i++) {
    threads.emplace_back(consumer, i);
  }

  for (auto& t: threads)
    t.join();

  return 0;
}
