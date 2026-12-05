// FLAWED: compiled to show the mistake, never run as a test. The detached
// thread keeps using the object after it has been destroyed, which is
// undefined behavior. Corrected in advanced/concurrency/worker-pool.
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <thread>

using namespace std::chrono_literals;

// [snippet:detached]
class Autosaver {  // FLAWED: starts a thread that outlives the object
public:
    Autosaver() {  // starts the autosave thread, then returns at once
        std::thread([this] {  // [this]: a raw pointer to this object
            while (!stopping_.load()) {  // reads this->stopping_
                std::this_thread::sleep_for(10ms);  // the object may die meanwhile
                saves_.fetch_add(1);  // "save the draft": writes this->saves_
                // Where it goes wrong: nothing ties this thread's life to the
                // object's. If the object was destroyed during the sleep above
                // (in main(), unique_ptr then frees its memory), this line
                // writes into freed memory anyway: a use after free, which is
                // undefined behavior. The loop test then reads stopping_ from
                // the same freed memory.
                // Both members being atomic does not help: atomics stop data
                // races between living threads; they cannot keep an object
                // alive.
            }
        }).detach();  // nobody will ever wait for this thread
        // detach() lets the thread run on with no owner, so no code can
        // ever join it: nothing can wait until it has stopped using `this`.
    }

    // The destructor only sets a flag. It returns at once, and then the
    // object's memory is freed, while the thread may still be asleep and
    // about to touch saves_ and stopping_. A correct version would also
    // wait for the thread to finish (join it) before returning.
    ~Autosaver() { stopping_.store(true); }  // asks, but does not wait

    int saves() const { return saves_.load(); }

private:
    // Shared by the creating thread and the autosave thread, so atomic.
    std::atomic<bool> stopping_{false};
    std::atomic<int> saves_{0};
};
// [/snippet:detached]

int main() {
    {
        auto saver = std::make_unique<Autosaver>();
        std::this_thread::sleep_for(35ms);
        std::cout << "saves before closing: " << saver->saves() << '\n';
    }  // the Autosaver is destroyed and its memory freed here
    std::this_thread::sleep_for(50ms);  // the detached thread is still running
    std::cout << "closed\n";
}
