#ifndef MODBUS_DEMO_H
#define MODBUS_DEMO_H

#include <stdint.h>

#define DebounceDelay 100
#define MAX_DIVIDER_VALUE 10000


extern uint32_t PIN1counter;
extern uint32_t PIN2counter;
extern uint32_t PIN3counter;
extern uint32_t PIN4counter;
extern uint32_t PIN5counter;

extern uint16_t PIN1divider;
extern uint16_t PIN2divider;
extern uint16_t PIN3divider;
extern uint16_t PIN4divider;
extern uint16_t PIN5divider;

extern volatile uint8_t is_transmision_timer;




#endif
