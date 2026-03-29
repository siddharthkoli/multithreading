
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
      for (int i = 0; i < n; i++)
        cv.notify_one();
    }
};

mutex outputMtx;

int C, N;

// Synchronization primitives
Semaphore board_queue(0);        // Signals passengers to board
Semaphore unboard_queue(0);      // Signals passengers to unboard  
Semaphore car_ready(0);          // Signals car that passengers are ready
Semaphore all_boarded(0);        // Signals car that all passengers boarded
Semaphore all_unboarded(0);      // Signals car that all passengers unboarded

mutex board_mutex;
int passengers_boarded = 0;

mutex unboard_mutex; 
int passengers_unboarded = 0;

void passenger_routine(function<void(int)> board, function<void(int)> unboard, int id) {
    while (true) {
        // Wait for car to be ready for boarding
        board_queue.acquire();
        
        // Board the car
        board(id);
        
        // Notify car that one more passenger boarded
        {
            lock_guard<mutex> lock(board_mutex);
            passengers_boarded++;
            if (passengers_boarded == C) {
                all_boarded.release(); // Signal car that we're full
            }
        }
        
        // Wait for car to finish ride and be ready for unboarding
        unboard_queue.acquire();
        
        // Unboard the car
        unboard(id);
        
        // Notify car that one more passenger unboarded
        {
            lock_guard<mutex> lock(unboard_mutex);
            passengers_unboarded++;
            if (passengers_unboarded == C) {
                all_unboarded.release(); // Signal car that everyone unboarded
            }
        }
    }
}

void car_routine(function<void()> load, function<void()> run, function<void()> unload) {
    while (true) {
        // Wait for passengers to be ready
        for (int i = 0; i < C; i++) {
            car_ready.acquire();
        }
        
        // Load passengers
        load();
        
        // Signal passengers to board
        board_queue.release(C);
        
        // Wait for all passengers to board
        all_boarded.acquire();
        
        // Reset boarded counter
        {
            lock_guard<mutex> lock(board_mutex);
            passengers_boarded = 0;
        }
        
        // Run the ride
        run();
        
        // Unload passengers
        unload();
        
        // Signal passengers to unboard
        unboard_queue.release(C);
        
        // Wait for all passengers to unboard
        all_unboarded.acquire();
        
        // Reset unboarded counter
        {
            lock_guard<mutex> lock(unboard_mutex);
            passengers_unboarded = 0;
        }
        
        // Signal that car is ready for next ride
        for (int i = 0; i < C; i++) {
            car_ready.release();
        }
    }
}

int main() {
    auto load = []() -> void {
        lock_guard<mutex> lock(outputMtx);
        cout << "Car is loading." << endl;
    };

    auto board = [](int i) -> void {
        lock_guard<mutex> lock(outputMtx);
        cout << "Passenger " << i << " boarded." << endl;
    };

    auto run = []() -> void {
        lock_guard<mutex> lock(outputMtx);
        cout << "Car is running." << endl;
        this_thread::sleep_for(chrono::milliseconds(500));
        cout << "Car has stopped." << endl;
    };

    auto unload = []() -> void {
        lock_guard<mutex> lock(outputMtx);
        cout << "Car is unloading." << endl;
    };

    auto unboard = [](int i) -> void {
        lock_guard<mutex> lock(outputMtx);
        cout << "Passenger " << i << " unboarded." << endl;
    };

    C = 2;
    N = 4;

    vector<thread> threads;
    
    // Start car thread
    threads.emplace_back(car_routine, load, run, unload);
    
    // Start passenger threads
    for (int i = 0; i < N; i++) {
        threads.emplace_back(passenger_routine, board, unboard, i);
    }
    
    // Initial signal that passengers are ready
    for (int i = 0; i < C; i++) {
        car_ready.release();
    }

    // Keep the program running
    this_thread::sleep_for(chrono::seconds(5));
    
    // In a real implementation, you'd need proper shutdown mechanism
    // For this example, we'll let it run briefly
    
    return 0;
}