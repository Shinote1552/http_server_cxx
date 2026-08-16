#include "../signal_waiter.hpp"
#include <minwindef.h>
#include <winnt.h>

#include <csignal>
#include <stdexcept>


struct SignalWaiter::Impl {
    HANDLE event = nullptr;

    static BOOL WINAPI HandlerRoutine(DWORD dwCtrlType);
    
};