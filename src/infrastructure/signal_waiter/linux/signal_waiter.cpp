#include "../signal_waiter.hpp"

#include <pthread.h>
#include <signal.h>

#include <cerrno>
#include <stdexcept>

struct SignalWaiter::Impl {
    sigset_t set_;

    explicit Impl(std::initializer_list<int> signals) {
        sigemptyset(&set_);
        for (int s : signals) sigaddset(&set_, s);
        // Блокируем сигналы в вызывающем потоке. Потоки, созданные после,
        // наследуют маску: сигналы не прерывают accept, а ждут в sigwait.
        if (pthread_sigmask(SIG_BLOCK, &set_, nullptr) != 0) {
            throw std::runtime_error("pthread_sigmask failed");
        }
    }
};

SignalWaiter::SignalWaiter(std::initializer_list<int> signals)
    : pImpl_(std::make_unique<Impl>(signals)) {
}

SignalWaiter::~SignalWaiter() = default;

void SignalWaiter::Wait() {
    int sig = 0;
    for (;;) {
        const int rc = sigwait(&pImpl_->set_, &sig);  // возвращает код ошибки, не errno
        if (rc != EINTR) {
            break;
        }
    }
}