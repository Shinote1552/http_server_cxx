#pragma once // SIGNAL_WAITER_H

#include <initializer_list>
#include <memory>

#include "../../app/deps/signal_interface.hpp"


// ВАЖНО: конструктор вызывать в main-потоке ДО создания других потоков.
// Linux: блокирует сигналы через pthread_sigmask (наследуется всеми потоками),
//        Wait() = sigwait без async-signal-safe-ограничений.
// Windows: список игнорируется (CTRL_C/CTRL_BREAK/CTRL_CLOSE),
// КОМПРОМИСС: SetConsoleCtrlHandler + Event. Один экземпляр на процесс
class SignalWaiter : public ISignalWaiter {
    public:
        explicit SignalWaiter(std::initializer_list<int> signals);
        ~SignalWaiter() override;

        void Wait() override;

        SignalWaiter(const SignalWaiter&) = delete; 
        SignalWaiter& operator=(const SignalWaiter&) = delete;

    private:
        struct Impl;
        std::unique_ptr<Impl> pImpl_;
};