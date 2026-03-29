#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>

const int N = 3;

std::atomic<int> waiting_customers{0};

std::condition_variable cv;
std::mutex mtx;

bool chair_free = true;

void customer_routine(int id) {
    std::cout << "Customer " << id << " arrived.\n";
    if (waiting_customers >= N) {
        std::cout << "Customer " << id << " leaving (waiting room full)\n";
        return;
    }
    waiting_customers++;
    std::cout << "Customer " << id << " is waiting. Total waiting: " << waiting_customers.load() << "\n";
    std::unique_lock<std::mutex> lock(mtx);
    cv.wait(lock, [&]() { return chair_free; });
    chair_free = false;
    std::cout << "Customer " << id << " is sitting on the chair. Total waiting: " << waiting_customers.load() << "\n";
    waiting_customers--;
    cv.notify_all();
}

void barber_routine() {
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]() { return !chair_free; });
        std::cout << "Barber is cutting hair. Total waiting: " << waiting_customers.load() << "\n";
        std::this_thread::sleep_for(std::chrono::seconds(1));
        chair_free = true;
        cv.notify_one();
    }
}

int main() {
    std::thread barber(barber_routine);
    const int cust_threads = 10;
    std::thread customers[cust_threads];
    for (int i = 0; i < cust_threads; ++i) {
        customers[i] = std::thread(customer_routine, i);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
    for (int i = 0; i < cust_threads; ++i) {
        customers[i].join();
    }

    barber.join();
    return 0;
}