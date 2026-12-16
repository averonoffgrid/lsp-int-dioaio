#include "definitions.h"
#include "inputs_handler.h"
#include "addresses.h"

#include <avr/io.h>
#include <EEPROM.h>

#if defined(WIRING)
 #include <Wiring.h>
#elif ARDUINO >= 100
 #include <Arduino.h>
#else
 #include <WProgram.h>
#endif




int PIN1_PinState;             // the current reading from the input pin
int PIN1_lastPinState = HIGH;   // the previous reading from the input pin
unsigned long PIN1_lastDebounceTime = 0;  // the last time the output pin was toggled

int PIN2_PinState;             // the current reading from the input pin
int PIN2_lastPinState = HIGH;   // the previous reading from the input pin
unsigned long PIN2_lastDebounceTime = 0;  // the last time the output pin was toggled

int PIN3_PinState;             // the current reading from the input pin
int PIN3_lastPinState = HIGH;   // the previous reading from the input pin
unsigned long PIN3_lastDebounceTime = 0;  // the last time the output pin was toggled

int PIN4_PinState;             // the current reading from the input pin
int PIN4_lastPinState = HIGH;   // the previous reading from the input pin
unsigned long PIN4_lastDebounceTime = 0;  // the last time the output pin was toggled

int PIN5_PinState;             // the current reading from the input pin
int PIN5_lastPinState = HIGH;   // the previous reading from the input pin
unsigned long PIN5_lastDebounceTime = 0;  // the last time the output pin was toggled


uint32_t PIN1counter = 0;
uint32_t PIN2counter = 0;
uint32_t PIN3counter = 0;
uint32_t PIN4counter = 0;
uint32_t PIN5counter = 0;

uint16_t PIN1divider = 0;
uint16_t PIN2divider = 0;
uint16_t PIN3divider = 0;
uint16_t PIN4divider = 0;
uint16_t PIN5divider = 0;



void DIGITAL_PIN1_reading() {
  // read the state of the switch into a local variable:
  int reading = digitalRead(DIGITAL_PIN1);


  if (reading != PIN1_lastPinState) {
    // reset the debouncing timer
    PIN1_lastDebounceTime = millis();
  }

  if ((millis() - PIN1_lastDebounceTime) > DebounceDelay) {
    // whatever the reading is at, it's been there for longer than the debounce
    // delay, so take it as the actual current state:

    // if the button state has changed:
    if (reading != PIN1_PinState) {
      PIN1_PinState = reading;

      // only toggle the LED if the new button state is HIGH
      if (PIN1_PinState == LOW) {
        Serial.println("countpin1");
        PIN1counter++;
		EEPROM.put(DIGITAL_PIN1_COUNTER_EE * 2, PIN1counter);		
      }
    }
  }
  // save the reading. Next time through the loop, it'll be the lastButtonState:
  PIN1_lastPinState = reading;
}


void DIGITAL_PIN2_reading() {
  // read the state of the switch into a local variable:
  int reading = digitalRead(DIGITAL_PIN2);


  if (reading != PIN2_lastPinState) {
    // reset the debouncing timer
    PIN2_lastDebounceTime = millis();
  }

  if ((millis() - PIN2_lastDebounceTime) > DebounceDelay) {
    // whatever the reading is at, it's been there for longer than the debounce
    // delay, so take it as the actual current state:

    // if the button state has changed:
    if (reading != PIN2_PinState) {
      PIN2_PinState = reading;

      // only toggle the LED if the new button state is HIGH
      if (PIN2_PinState == LOW) {
        Serial.println("countpin2");
        PIN2counter++;
		EEPROM.put(DIGITAL_PIN2_COUNTER_EE * 2, PIN2counter);
      }
    }
  }
  // save the reading. Next time through the loop, it'll be the lastButtonState:
  PIN2_lastPinState = reading;
}


void DIGITAL_PIN3_reading() {
  // read the state of the switch into a local variable:
  int reading = digitalRead(DIGITAL_PIN3);


  if (reading != PIN3_lastPinState) {
    // reset the debouncing timer
    PIN3_lastDebounceTime = millis();
  }

  if ((millis() - PIN3_lastDebounceTime) > DebounceDelay) {
    // whatever the reading is at, it's been there for longer than the debounce
    // delay, so take it as the actual current state:

    // if the button state has changed:
    if (reading != PIN3_PinState) {
      PIN3_PinState = reading;

      // only toggle the LED if the new button state is HIGH
      if (PIN3_PinState == LOW) {
        Serial.println("countpin3");
        PIN3counter++;
		EEPROM.put(DIGITAL_PIN3_COUNTER_EE * 2, PIN3counter);
      }
    }
  }
  // save the reading. Next time through the loop, it'll be the lastButtonState:
  PIN3_lastPinState = reading;
}


void DIGITAL_PIN4_reading() {
  // read the state of the switch into a local variable:
  int reading = digitalRead(DIGITAL_PIN4);


  if (reading != PIN4_lastPinState) {
    // reset the debouncing timer
    PIN4_lastDebounceTime = millis();
  }

  if ((millis() - PIN4_lastDebounceTime) > DebounceDelay) {
    // whatever the reading is at, it's been there for longer than the debounce
    // delay, so take it as the actual current state:

    // if the button state has changed:
    if (reading != PIN4_PinState) {
      PIN4_PinState = reading;

      // only toggle the LED if the new button state is HIGH
      if (PIN4_PinState == LOW) {
        Serial.println("countpin4");
        PIN4counter++;
		EEPROM.put(DIGITAL_PIN4_COUNTER_EE * 2, PIN4counter);
      }
    }
  }
  // save the reading. Next time through the loop, it'll be the lastButtonState:
  PIN4_lastPinState = reading;
}

void DIGITAL_PIN5_reading() {
  // read the state of the switch into a local variable:
  int reading = digitalRead(DIGITAL_PIN5);


  if (reading != PIN5_lastPinState) {
    // reset the debouncing timer
    PIN5_lastDebounceTime = millis();
  }

  if ((millis() - PIN5_lastDebounceTime) > DebounceDelay) {
    // whatever the reading is at, it's been there for longer than the debounce
    // delay, so take it as the actual current state:

    // if the button state has changed:
    if (reading != PIN5_PinState) {
      PIN5_PinState = reading;

      // only toggle the LED if the new button state is HIGH
      if (PIN5_PinState == LOW) {
        Serial.println("countpin5");
        PIN5counter++;
		EEPROM.put(DIGITAL_PIN5_COUNTER_EE * 2, PIN5counter);		
      }
    }
  }
  // save the reading. Next time through the loop, it'll be the lastButtonState:
  PIN5_lastPinState = reading;
}

void DIGITAL_ALL_reading(){
	
	DIGITAL_PIN1_reading();
	DIGITAL_PIN2_reading();
	DIGITAL_PIN3_reading();
	DIGITAL_PIN4_reading();
	DIGITAL_PIN5_reading();
	
}