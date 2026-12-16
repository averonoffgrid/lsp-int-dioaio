#ifndef INPUTS_HANDLER_H
#define INPUTS_HANDLER_H

#include <stdint.h>

#define DebounceDelay 100

//int PIN1_PinState;             // the current reading from the input pin
//int PIN1_lastPinState;   // the previous reading from the input pin
//unsigned long PIN1_lastDebounceTime;  // the last time the output pin was toggled
//
//int PIN2_PinState;             // the current reading from the input pin
//int PIN2_lastPinState;   // the previous reading from the input pin
//unsigned long PIN2_lastDebounceTime;  // the last time the output pin was toggled
//
//int PIN3_PinState;             // the current reading from the input pin
//int PIN3_lastPinState;   // the previous reading from the input pin
//unsigned long PIN3_lastDebounceTime;  // the last time the output pin was toggled
//
//int PIN4_PinState;             // the current reading from the input pin
//int PIN4_lastPinState;   // the previous reading from the input pin
//unsigned long PIN4_lastDebounceTime;  // the last time the output pin was toggled
//
//int PIN5_PinState;             // the current reading from the input pin
//int PIN5_lastPinState;   // the previous reading from the input pin
//unsigned long PIN5_lastDebounceTime;  // the last time the output pin was toggled


void DIGITAL_PIN1_reading();
void DIGITAL_PIN2_reading();
void DIGITAL_PIN3_reading();
void DIGITAL_PIN4_reading();
void DIGITAL_PIN5_reading();
void DIGITAL_ALL_reading();


//uint32_t PIN1counter;
//uint32_t PIN2counter;
//uint32_t PIN3counter;
//uint32_t PIN4counter;
//uint32_t PIN5counter;
//
//uint16_t PIN1divider;
//uint16_t PIN2divider;
//uint16_t PIN3divider;
//uint16_t PIN4divider;
//uint16_t PIN5divider;

#endif