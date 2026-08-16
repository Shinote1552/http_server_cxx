#pragma once // SIGNAL_WAITER_H

#include <initializer_list>
#include <memory>

#include "../../app/deps/signal_interface.hpp"


class SignalWaiter : public ISignalWaiter {
    public:
        // Принимает список сигналов (например, {SIGTERM, SIGINT}).
        // На Windows список игнорируется (используются CTRL_C_EVENT/CTRL_BREAK_EVENT).
        explicit SignalWaiter(std::initializer_list<int> signals);
        ~SignalWaiter() override;

        void Wait() override;

        SignalWaiter(const SignalWaiter&) = delete; 
        SignalWaiter& operator=(const SignalWaiter&) = delete;

    private:
        struct Impl;
        std::unique_ptr<Impl> pImpl_;
};