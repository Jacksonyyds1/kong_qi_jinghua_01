#include "ameba_soc.h"     // Rt l8721 d主头文件

#include "TimeEvent.h"     // Custom header files

#include "os_wrapper.h"    // Rtos related



/*========================================= Types ========================================*/
typedef struct TIMEREVENT_STRUCT
{
    uint16_t Time;              ///! The rest time of this event

    uint16_t SetTimeInterval;   ///! The rest time of this event

    void (*Event)(void);        ///! The event handler's function 

} _TIMEREVENT_STRUCT;

/*================================ Definitions ==============================*/
#define _INACTIVE_TIMER_EVENT   (0xFFFF)
#define _MAX_EVENT_AMOUNT       (12)    ///! The amount of all soft timer events.


/*================================== Variables ==============================*/
static struct TIMEREVENT_STRUCT TimerEvent[_MAX_EVENT_AMOUNT];

/**
 *Initialize timer event system
 */
void fw_timer_event_Init(void)
{
    uint8_t i;
    
    // Initialize the timer event array

    for (i = 0; i < _MAX_EVENT_AMOUNT; i++)
    {
        TimerEvent[i].Time = _INACTIVE_TIMER_EVENT;
        TimerEvent[i].SetTimeInterval = 0;
        TimerEvent[i].Event = NULL;
    }

}


/**
 *Cancel a timer event
 */
void fw_timer_event_CancelTimerEvent(void (*Event)(void))
{
    uint8_t timereventcnt;

    for (timereventcnt = 0; timereventcnt < _MAX_EVENT_AMOUNT; timereventcnt++)
    {
        if (TimerEvent[timereventcnt].Event == Event)
        {
            TimerEvent[timereventcnt].Time = _INACTIVE_TIMER_EVENT;
            TimerEvent[timereventcnt].Event = NULL;
        }
    }

}

/**
 *Cancel all timer events
 */
void fw_timer_event_CancelAllTimerEvent(void)
{
    uint8_t timereventcnt;

    for (timereventcnt = 0; timereventcnt < _MAX_EVENT_AMOUNT; timereventcnt++)
    {
        TimerEvent[timereventcnt].Time = _INACTIVE_TIMER_EVENT;
        TimerEvent[timereventcnt].SetTimeInterval = 0;
        TimerEvent[timereventcnt].Event = NULL;
    }

}

/**
 *Add new function into timer event
 */
uint8_t fw_timer_event_ActiveTimerEvent(uint16_t msTime, void (*Event)(void))
{
    uint8_t timereventcnt;
    uint16_t stTimeInterval;
    uint8_t result = _FALSE;

    if (Event == NULL) {
        return _FALSE;
    }

    stTimeInterval = msTime;
    if (!stTimeInterval) {
        stTimeInterval = 1;
    }

    // Check if the same event already exists

    for (timereventcnt = 0; timereventcnt < _MAX_EVENT_AMOUNT; timereventcnt++)
    {
        if ((TimerEvent[timereventcnt].Time != _INACTIVE_TIMER_EVENT) && 
            (TimerEvent[timereventcnt].Event == Event))
        {
            TimerEvent[timereventcnt].Time = stTimeInterval;
            TimerEvent[timereventcnt].SetTimeInterval = stTimeInterval;
            result = _FALSE;
            goto exit;
        }
    }

    // Find free slots

    for (timereventcnt = 0; timereventcnt < _MAX_EVENT_AMOUNT; timereventcnt++)
    {
        if (TimerEvent[timereventcnt].Time == _INACTIVE_TIMER_EVENT)
        {
            TimerEvent[timereventcnt].Time = stTimeInterval;
            TimerEvent[timereventcnt].SetTimeInterval = stTimeInterval;
            TimerEvent[timereventcnt].Event = Event;
            result = _TRUE;
            goto exit;
        }
    }

exit:

    return result;
}

/**
 *Timer event handler -Called in the main loop
 */
void fw_timer_event_Handler(void)
{
    uint8_t timereventcnt;

    for (timereventcnt = 0; timereventcnt < _MAX_EVENT_AMOUNT; timereventcnt++)
    {
        if (TimerEvent[timereventcnt].Time == 0)
        {
            TimerEvent[timereventcnt].Time = TimerEvent[timereventcnt].SetTimeInterval;
            
            // Calling callback function

            if (TimerEvent[timereventcnt].Event != NULL)
            {

                (*TimerEvent[timereventcnt].Event)();

            }
        }
    }

}
/**
 *Called in 1ms interrupt service function
 */
void fw_timer_event_isr_1ms(void)
{
    uint8_t timereventcnt;
    
    // Note: Do not use mutex locks during interrupts to avoid deadlocks

    for (timereventcnt = 0; timereventcnt < _MAX_EVENT_AMOUNT; timereventcnt++)
    {
        if (TimerEvent[timereventcnt].Time != _INACTIVE_TIMER_EVENT)
        {
            if (TimerEvent[timereventcnt].Time > 0)
            {
                TimerEvent[timereventcnt].Time--;
            }
        }
    }
}