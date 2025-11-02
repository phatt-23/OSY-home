#include "Task.h"

Task::Task() {

}

void* Task::PThreadRoutine(void* context) {
    return ((Task*)context)->Routine();
}

