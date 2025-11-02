#pragma once

class Task {
public:
    Task();
    virtual ~Task() = default;
    virtual void* Routine() = 0;

    static void* PThreadRoutine(void* context);

private:
    int m_ThreadID;
};
