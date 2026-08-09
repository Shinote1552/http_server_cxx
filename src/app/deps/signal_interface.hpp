#pragma once  // SIGNAL_I_H

class ISignalWaiter {
public:
    virtual ~ISignalWaiter() = default;
    
    // Блокирующая операция
    virtual void Wait() = 0;
};

