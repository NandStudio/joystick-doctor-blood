#include <windows.h>

void *jd_timer_open(void) {
    return CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
}

// Windows counts timer waits in steps of 100 ns, and a negative time is relative.
void jd_timer_wait(void *timer, unsigned long long ns) {
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)(ns / 100);
    if (SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) WaitForSingleObject(timer, INFINITE);
}

void jd_timer_close(void *timer) { CloseHandle(timer); }
