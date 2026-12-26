#include "../signal_waiter.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>  // не minwindef.h/winnt.h напрямую

#include <stdexcept>

namespace {
    // Один SignalWaiter на процесс: статический хендлер должен добраться до события.
    HANDLE g_event = nullptr;

    BOOL WINAPI HandlerRoutine(DWORD ctrlType) {
        switch (ctrlType) {
            case CTRL_C_EVENT:
            case CTRL_BREAK_EVENT:
            case CTRL_CLOSE_EVENT:
                // Выполняется во внедрённом системой потоке.
                // SetEvent — единственное, что здесь делаем (безопасно).
                if (g_event != nullptr) SetEvent(g_event);
                return TRUE;
            default:
                return FALSE;
        }
    }
}

struct SignalWaiter::Impl {
    HANDLE event = nullptr;

    Impl() {
        event = CreateEventW(nullptr, TRUE, FALSE, nullptr);  // manual reset
        if (event == nullptr) throw std::runtime_error("CreateEvent failed");
        g_event = event;
        if (!SetConsoleCtrlHandler(HandlerRoutine, TRUE)) {
            g_event = nullptr;
            CloseHandle(event);
            throw std::runtime_error("SetConsoleCtrlHandler failed");
        }
    }

    ~Impl() {
        SetConsoleCtrlHandler(HandlerRoutine, FALSE);
        g_event = nullptr;
        if (event != nullptr) CloseHandle(event);
    }
};

SignalWaiter::SignalWaiter(std::initializer_list<int> signals)
    : pImpl_(std::make_unique<Impl>()) {
    (void)signals;  // на Windows список игнорируется
}

SignalWaiter::~SignalWaiter() = default;

void SignalWaiter::Wait() {
    WaitForSingleObject(pImpl_->event, INFINITE);
}