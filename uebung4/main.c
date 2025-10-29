#include "nnxt.h"
#include "limits.h"

typedef uint8_t EventType;
volatile uint16_t event_flags;


void setEvent(EventType ev) {
    if (ev >= 16) return;
    taskENTER_CRITCAL();
    event_flags |= 1 << ev;
    taskEXIT_CRITICAL();
}
uint8_t eventIsSet(EventType ev) {
    if (ev >= 16) return 0;
    return (event_flags >> ev) & 1;
}
void clearEvent(EventType ev) {
    if (ev >= 16) return;
    taskENTER_CRITICAL();
    event_flags &= ~(1 << ev);
    taskEXIT_CRITICAL();
}

void print() {
    taskENTER_CRITICAL();
    NNXT_LCD_DisplayStringAtLine(0, "0b");
    for (EventType ev = 0; ev < 16; ev++) {
        NNXT_LCD_DisplayStringAt((16+2-ev)*8, 0, eventIsSet(ev) ? "1" : "0", LEFT_MODE);
    }
    taskEXIT_CRITICAL();
}

// 5 Timer merken
// - TimerIndex -> time & EventType

#define TIMERS_COUNT 5

typedef uint8_t TimerType;
typedef struct {
    uint8_t isRunning;
    EventType ev;
    uint32_t time;
    uint32_t startTime;
} Timer;

volatile Timer timers[TIMERS_COUNT]={0};

void setTimer(TimerType timer, uint32_t time, EventType ev){
    taskENTER_CRITICAL();
    timers[timer].time = time;
    timers[timer].ev = ev;
    taskEXIT_CRITICAL();
}
void startTimer(TimerType timer){
    taskENTER_CRITICAL();
    timers[timer].startTime = GetSysTime();
    timers[timer].isRunning = 1;
    taskEXIT_CRITICAL();
}

void cancelTimer(TimerType timer){
    timers[timer].isRunning = 0;
}

void checkTimersTask(){
    while(1){
        Delay(1);
        uint32_t now = GetSysTime();
        taskENTER_CRITICAL();
        for (uint8_t i = 0; i < TIMERS_COUNT; i++){
            if(timers[i].isRunning && (now >= timers[i].startTime + timers[i].time)){
                cancelTimer(i);
                setEvent(timers[i].ev);
            }
        }
        taskEXIT_CRITICAL();
    }
}

int main(){
    CreateAndStartTask(checkTimersTask);
   	return 0;
}

