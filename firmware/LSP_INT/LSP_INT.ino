/*
    Kontroler modbus,
    Sterowanie transceiver PIN4
    ID tymczasowo stale, przepiac na dipswitch
    BR 19200 8N2 (v1.4.0)
*/
#warning dodac szerszy zakres dla IO po I2C

#include <EEPROM.h>
#include <math.h>
#include "src/ModbusSlave.h"
#include "src/definitions.h"
#include "src/addresses.h"
#include "src/SENSOR_handler.h"
#include <Wire.h>
#include "src/SoftPWM.h"
#include "src/inputs_handler.h"
#include "LSP_INT.h"

/**
    GENERAL-DEFINICJE USTAWIONE NA SZTYWNO
*/
//temp variable
#define DEFAULT_ID 24
volatile uint8_t SLAVE_ID = DEFAULT_ID;

/* slave id = 1, control-pin = 8, baud = 9600
*/
#define CTRL_PIN 4
#define BAUDRATE 19200 // LSP-INT v1.4.0: AVERON RS485 19200 8N2
#define SOFT_DATE  3123


#define PIN_MODE_INPUT 0
#define PIN_MODE_OUTPUT 1

/**
    PCF object declaration.
*/
struct pcf8575_data {
  uint8_t  address;
  uint16_t pins_direction;
  uint16_t pins_value;
};

//address is |0100|A0|A1|A2|
//int pcf8575_address = 0x20; //0100000 (7bit)
uint16_t dataReceive; //16bit data received
uint16_t dataSend;  //16bit data sent
struct pcf8575_data pcf_data[8];
volatile bool valid_frame;

volatile unsigned long timerBlink = 0;
#define timerBlinkPeriod  100
volatile uint8_t led_blink_status = 0;
volatile uint8_t led_blink_value = 0;

extern softPWMChannel _softpwm_channels[SOFTPWM_MAXCHANNELS];
/**
   DS object declaration.
*/

extern OneWire oneWire; //Podłączenie do A5
extern DallasTemperature sensors; //Przekazania informacji do biblioteki

extern volatile unsigned long ds_read_timer;
extern DeviceAddress sensor_address_array[16];

// OneWire oneWire(12); //Podłączenie do A5
// DallasTemperature sensors(&oneWire); //Przekazania informacji do biblioteki

// volatile unsigned long ds_read_timer = 0;
volatile unsigned long ds_timer_val = 1000;
extern DeviceAddress tempDeviceAddress;
// DeviceAddress sensor_address_array[16];

/**
    Modbus object declaration.
*/
Modbus slave(Serial1, SLAVE_ID, CTRL_PIN);

void setup(void) {
	uint16_t eepromValue;
	
	SoftPWMBegin();  //  pinMode(LED_BUILTIN, OUTPUT);
	
	SoftPWMSet(13, 0);
	
	SoftPWMSetFadeTime(13, 1000, 1000);
	
	// RS485 control pin must be output
	pinMode(CTRL_PIN, OUTPUT);
	
	//DIGITAL PIN
	pinMode(DIGITAL_PIN1, INPUT);
	pinMode(DIGITAL_PIN2, INPUT);
	pinMode(DIGITAL_PIN3, INPUT);
	pinMode(DIGITAL_PIN4, INPUT);
	pinMode(DIGITAL_PIN5, INPUT);

	//ANALOG PIN OUTPUT
	pinMode(PIN_ANALOG_OUT1, OUTPUT);//Konfiguracja pinu jako wyjścia
	pinMode(PIN_ANALOG_OUT2, OUTPUT);//Konfiguracja pinu jako wyjścia
	
	// DEFAULT: the default analog reference of 5 volts (on 5V Arduino boards) or 3.3 volts (on 3.3V Arduino boards)
	// INTERNAL: an built-in reference, equal to 1.1 volts on the ATmega168 or ATmega328P and 2.56 volts on the ATmega8 (not available on the Arduino Mega)
	// INTERNAL1V1: a built-in 1.1V reference (Arduino Mega only)
	// INTERNAL2V56: a built-in 2.56V reference (Arduino Mega only)
	// EXTERNAL: the voltage applied to the AREF pin (0 to 5V only) is used as the reference.
	analogReference(INTERNAL);//Ustawienie odniesienia do czytania wartosci analogowych

	pinMode(PIN_ANALOG_IN1, INPUT);//Konfiguracja pinu jako wejścia
	pinMode(PIN_ANALOG_IN2, INPUT);//Konfiguracja pinu jako wejścia
	
	//TRIAC  
	pinMode(PIN_TK1, OUTPUT);
	pinMode(PIN_TK2, OUTPUT);
	pinMode(PIN_TK3, OUTPUT);
	pinMode(PIN_TK4, OUTPUT);

	//SETTING
	//ANALOG OUTPUT
	EEPROM.get(ANALOG_OUTPUT1_EE * 2, eepromValue);
    if (eepromValue <= 1000) {
		float conv_value=(float)eepromValue/1000*255;
		analogWrite(PIN_ANALOG_OUT1, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
    }else{
        EEPROM.put(ANALOG_OUTPUT1_EE * 2, 0);
        analogWrite(PIN_ANALOG_OUT1, 0); //Generujemy sygnał o zadanym wypełnieniu              
    }
	EEPROM.get(ANALOG_OUTPUT2_EE * 2, eepromValue);
    if (eepromValue <= 1000) {
		float conv_value=(float)eepromValue/1000*255;
		analogWrite(PIN_ANALOG_OUT2, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
    }else{
        EEPROM.put(ANALOG_OUTPUT2_EE * 2, 0);
        analogWrite(PIN_ANALOG_OUT2, 0); //Generujemy sygnał o zadanym wypełnieniu              
    }

	//TRIAC
  	EEPROM.get(PIN_TK1_EE * 2, eepromValue);        
	if (eepromValue == 0) {
        digitalWrite(PIN_TK1, HIGH);	//ustawiamy stan wysoki  na wyjsciu , żeby triak się załączył - na odwrót
    }else{
		digitalWrite(PIN_TK1, LOW);	//ustawiamy stan niski na wyjsciu             
    }
	EEPROM.get(PIN_TK2_EE * 2, eepromValue);        
	if (eepromValue == 0) {
        digitalWrite(PIN_TK2, HIGH);
    }else{
		digitalWrite(PIN_TK2, LOW); //			
    }
    EEPROM.get(PIN_TK3_EE * 2, eepromValue);        
	if (eepromValue == 0){
        digitalWrite(PIN_TK3, HIGH);
    }else{
		digitalWrite(PIN_TK3, LOW); 
    }
	EEPROM.get(PIN_TK4_EE * 2, eepromValue);        
	if (eepromValue == 0) {
        digitalWrite(PIN_TK4, HIGH);  
    }else{
		digitalWrite(PIN_TK4, LOW);           
    }
		
	EEPROM.get(DIGITAL_PIN1_COUNTER_EE * 2, PIN1counter);
	EEPROM.get(DIGITAL_PIN2_COUNTER_EE * 2, PIN2counter);
	EEPROM.get(DIGITAL_PIN3_COUNTER_EE * 2, PIN3counter);
	EEPROM.get(DIGITAL_PIN4_COUNTER_EE * 2, PIN4counter);
	EEPROM.get(DIGITAL_PIN5_COUNTER_EE * 2, PIN5counter);

	EEPROM.get(DIGITAL_PIN1_DIVIDER_EE * 2, PIN1divider);
	EEPROM.get(DIGITAL_PIN2_DIVIDER_EE * 2, PIN2divider);
	EEPROM.get(DIGITAL_PIN3_DIVIDER_EE * 2, PIN3divider);
	EEPROM.get(DIGITAL_PIN4_DIVIDER_EE * 2, PIN4divider);
	EEPROM.get(DIGITAL_PIN5_DIVIDER_EE * 2, PIN5divider);

	if (PIN1divider == 0 || PIN1divider > 10000) {
		PIN1divider = 1;
		EEPROM.put(DIGITAL_PIN1_DIVIDER_EE * 2, PIN1divider);
	}
	
	if (PIN2divider == 0 || PIN2divider > 10000) {
		PIN2divider = 1;
		EEPROM.put(DIGITAL_PIN2_DIVIDER_EE * 2, PIN2divider);
	}
	
	if (PIN3divider == 0 || PIN3divider > 10000) {
		PIN3divider = 1;
		EEPROM.put(DIGITAL_PIN3_DIVIDER_EE * 2, PIN3divider);
	}
	
	if (PIN4divider == 0 || PIN4divider > 10000) {
		PIN4divider = 1;
		EEPROM.put(DIGITAL_PIN4_DIVIDER_EE * 2, PIN4divider);
	}
	
	if (PIN5divider == 0 || PIN5divider > 10000) {
		PIN5divider = 1;
		EEPROM.put(DIGITAL_PIN5_DIVIDER_EE * 2, PIN5divider);
	}
		


	
	sensors.begin(); //Inicjalizacja czujnikow
	Search_DS_all();



  
	Wire.begin();
	for (int i = 0; i <= 7; i++) {
		EEPROM.get(PCF_ADDRESS_0_EE  + i * 5, pcf_data[i]);

		Wire.beginTransmission(i | 0x20);
		if (Wire.endTransmission() == 0) { //okay!
		  pcf_data[i].address = i;
		  pcf8575_write(i | 0x20, pcf_data[i].pins_direction);
		  pcf8575_write(i | 0x20, pcf_data[i].pins_value);
		} else {
		  pcf_data[i].address = 0xFF;

		}
		EEPROM.put(PCF_ADDRESS_0_EE + i * 5, pcf_data[i]);
	}
  
  
  	ModbusConfigurationSetup();
	
  
}

void loop() {
	TransmissionLedSignalizationMaintenance();

  DIGITAL_ALL_reading(); //odczyt wejsc z debounce
  slave.poll(); 
  

  if  ( (millis() - ds_read_timer) >= ds_timer_val) { // ewentualny zapis do eeproma
    //I2C
    //    dataReceive = pcf8575_read(); //read the pcf8575 pins
    /*
      Read, 1111111111111101 - p1 pressed
      Read, 1111111111111011 - p2 pressed
      Read, 1111111111110111 - p3 pressed
    */
    //I2C
    ds_read_timer = millis();
    //    sensors.requestTemperatures(); //get temperature value
    sensors.setWaitForConversion(false);  // makes it async
    sensors.requestTemperatures();
    sensors.setWaitForConversion(true);

  }
	//PCF RREAD
    for (int i = 0; i <= 7; i++) {
		Wire.beginTransmission(i | 0x20);
		pcf_data[i].pins_direction = ((pcf8575_read(i | 0x20))<<16);
		pcf_data[i].pins_value = ((pcf8575_read(i | 0x20)));
	}
}

/**
   Handel Read Input Status (FC=01)
   write back the values from digital pins (output status).

   handler functions must return void and take:
        uint8_t  fc - function code.
        uint16_t address - first register/coil address.
        uint16_t length/status - length of data / coil status.
*/
uint8_t readCoil(uint8_t fc, uint16_t address, uint16_t length) {
	//address++;	
	bool read_input;
	bool value;
	//chwilow zwracam zera
	for (int i = 0; i < length; i++) {
	
		switch (address + i) {
			case PIN_TK1_SET:
				EEPROM.get(PIN_TK1_EE * 2, value);
				slave.writeCoilToBuffer(i, value);
				break;
			case PIN_TK2_SET:
				EEPROM.get(PIN_TK2_EE * 2, value);
				slave.writeCoilToBuffer(i, value);
				break;
			case PIN_TK3_SET:
				EEPROM.get(PIN_TK3_EE * 2, value);
				slave.writeCoilToBuffer(i, value);
				break;
			case PIN_TK4_SET:
				EEPROM.get(PIN_TK4_EE * 2, value);
				slave.writeCoilToBuffer(i, value);
				break;
		
			case DIGITAL_PIN1_STAT:
				read_input = digitalRead(DIGITAL_PIN1);
				read_input = !read_input;
				slave.writeCoilToBuffer(i, read_input);
				break;
			case DIGITAL_PIN2_STAT:
				read_input = digitalRead(DIGITAL_PIN2);
				read_input = !read_input;
				slave.writeCoilToBuffer(i, read_input);
				break;
			case DIGITAL_PIN3_STAT:
				read_input = digitalRead(DIGITAL_PIN3);
				read_input = !read_input;
				slave.writeCoilToBuffer(i, read_input);
				break;
			case DIGITAL_PIN4_STAT:
				read_input = digitalRead(DIGITAL_PIN4);
				read_input = !read_input;
				slave.writeCoilToBuffer(i, read_input);
				break;		
			case DIGITAL_PIN5_STAT:
				read_input = digitalRead(DIGITAL_PIN5);
				read_input = !read_input;
				slave.writeCoilToBuffer(i, read_input);
				break;
			default:
				break;
		}
	}
	return STATUS_OK;
}


/**
   Handel Read Holding Registers (FC=03)
   write back the values from eeprom (holding registers).
*/
uint8_t readHoldingRegister(uint8_t fc, uint16_t address, uint16_t length) {
	uint16_t eepromValue;
	uint16_t valueAnalog;
	//address++;
	// read program memory.
	for (int i = 0; i < length; i++) {

		switch (address + i) {
		
			case DS_ROMCODE_SENSOR1_0:
			case DS_ROMCODE_SENSOR1_1:
			case DS_ROMCODE_SENSOR1_2:
			case DS_ROMCODE_SENSOR1_3:
			case DS_ROMCODE_SENSOR2_0:
			case DS_ROMCODE_SENSOR2_1:
			case DS_ROMCODE_SENSOR2_2:
			case DS_ROMCODE_SENSOR2_3:
			case DS_ROMCODE_SENSOR3_0:
			case DS_ROMCODE_SENSOR3_1:
			case DS_ROMCODE_SENSOR3_2:
			case DS_ROMCODE_SENSOR3_3:
			case DS_ROMCODE_SENSOR4_0:
			case DS_ROMCODE_SENSOR4_1:
			case DS_ROMCODE_SENSOR4_2:
			case DS_ROMCODE_SENSOR4_3:
			case DS_ROMCODE_SENSOR5_0:
			case DS_ROMCODE_SENSOR5_1:
			case DS_ROMCODE_SENSOR5_2:
			case DS_ROMCODE_SENSOR5_3:
			case DS_ROMCODE_SENSOR6_0:
			case DS_ROMCODE_SENSOR6_1:
			case DS_ROMCODE_SENSOR6_2:
			case DS_ROMCODE_SENSOR6_3:
			case DS_ROMCODE_SENSOR7_0:
			case DS_ROMCODE_SENSOR7_1:
			case DS_ROMCODE_SENSOR7_2:
			case DS_ROMCODE_SENSOR7_3:
			case DS_ROMCODE_SENSOR8_0:
			case DS_ROMCODE_SENSOR8_1:
			case DS_ROMCODE_SENSOR8_2:
			case DS_ROMCODE_SENSOR8_3:
			case DS_ROMCODE_SENSOR9_0:
			case DS_ROMCODE_SENSOR9_1:
			case DS_ROMCODE_SENSOR9_2:
			case DS_ROMCODE_SENSOR9_3:
			case DS_ROMCODE_SENSOR10_0:
			case DS_ROMCODE_SENSOR10_1:
			case DS_ROMCODE_SENSOR10_2:
			case DS_ROMCODE_SENSOR10_3:
			case DS_ROMCODE_SENSOR11_0:
			case DS_ROMCODE_SENSOR11_1:
			case DS_ROMCODE_SENSOR11_2:
			case DS_ROMCODE_SENSOR11_3:
			case DS_ROMCODE_SENSOR12_0:
			case DS_ROMCODE_SENSOR12_1:
			case DS_ROMCODE_SENSOR12_2:
			case DS_ROMCODE_SENSOR12_3:
			case DS_ROMCODE_SENSOR13_0:
			case DS_ROMCODE_SENSOR13_1:
			case DS_ROMCODE_SENSOR13_2:
			case DS_ROMCODE_SENSOR13_3:
			case DS_ROMCODE_SENSOR14_0:
			case DS_ROMCODE_SENSOR14_1:
			case DS_ROMCODE_SENSOR14_2:
			case DS_ROMCODE_SENSOR14_3:
			case DS_ROMCODE_SENSOR15_0:
			case DS_ROMCODE_SENSOR15_1:
			case DS_ROMCODE_SENSOR15_2:
			case DS_ROMCODE_SENSOR15_3:
			case DS_ROMCODE_SENSOR16_0:
			case DS_ROMCODE_SENSOR16_1:
			case DS_ROMCODE_SENSOR16_2:
			case DS_ROMCODE_SENSOR16_3:
			
				uint16_t temp_romcode;
				uint8_t temp_array_address;
				temp_array_address = (address + i - DS_ROMCODE_SENSOR1_0) / 4;
			
				switch ((address + i - DS_ROMCODE_SENSOR1_0) % 4) {
					case 0:
					temp_romcode = (sensor_address_array[temp_array_address][1]) | ((sensor_address_array[temp_array_address][0]) << 8);
					break;
					case 1:
					temp_romcode = (sensor_address_array[temp_array_address][3]) | ((sensor_address_array[temp_array_address][2]) << 8);
					break;
					case 2:
					temp_romcode = (sensor_address_array[temp_array_address][5]) | ((sensor_address_array[temp_array_address][4]) << 8);
					break;
					case 3:
					temp_romcode = (sensor_address_array[temp_array_address][7]) | ((sensor_address_array[temp_array_address][6]) << 8);
					break;
					default:
					temp_romcode = 0xFFFF;
					break;
			
				}
				//        sensors.getAddress(tempDeviceAddress, 0);
				slave.writeRegisterToBuffer(i, temp_romcode);
				//Wyswietlenie informacji
				break;
		
			case DS_SENSOR1:
			case DS_SENSOR2:
			case DS_SENSOR3:
			case DS_SENSOR4:
			case DS_SENSOR5:
			case DS_SENSOR6:
			case DS_SENSOR7:
			case DS_SENSOR8:
			case DS_SENSOR9:
			case DS_SENSOR10:
			case DS_SENSOR11:
			case DS_SENSOR12:
			case DS_SENSOR13:
			case DS_SENSOR14:
			case DS_SENSOR15:
			case DS_SENSOR16:
				{
					// Stable signed wire format: Celsius * 8; 0x8000 means unavailable.
					const float c = sensors.getTempC(sensor_address_array[address + i - DS_SENSOR1]);
					const uint16_t raw = (isfinite(c) && c >= -55.0f && c <= 125.0f)
						? (uint16_t)(int16_t)lroundf(c * 8.0f) : 0x8000u;
					slave.writeRegisterToBuffer(i, raw);
				}
				break;
			case ANALOG_OUTPUT1:
				EEPROM.get(ANALOG_OUTPUT1_EE * 2, eepromValue);          
				slave.writeRegisterToBuffer(i, eepromValue);
				break;
			case ANALOG_OUTPUT2:
				EEPROM.get(ANALOG_OUTPUT2_EE * 2, eepromValue);             
				slave.writeRegisterToBuffer(i, eepromValue);
				break;
			case ANALOG_INPUT1:
				valueAnalog=analogRead(PIN_ANALOG_IN1);
				slave.writeRegisterToBuffer(i,valueAnalog);
				break;
			case ANALOG_INPUT2:
				valueAnalog=analogRead(PIN_ANALOG_IN2);
				slave.writeRegisterToBuffer(i, valueAnalog);
				break;
		
		
			case DIGITAL_PIN1_COUNTER_H:
				slave.writeRegisterToBuffer(i,	(uint16_t)((PIN1counter / (PIN1divider ? PIN1divider : 1u)) >> 16) );
				break;
			case DIGITAL_PIN1_COUNTER_L:
				slave.writeRegisterToBuffer(i,	(uint16_t)(PIN1counter / (PIN1divider ? PIN1divider : 1u)) );
				break;
			case DIGITAL_PIN1_DIVIDER:
				slave.writeRegisterToBuffer(i, PIN1divider);
				break;
		
			case DIGITAL_PIN2_COUNTER_H:
				slave.writeRegisterToBuffer(i,	(uint16_t)((PIN2counter / (PIN2divider ? PIN2divider : 1u)) >> 16) );
				break;
			case DIGITAL_PIN2_COUNTER_L:
				slave.writeRegisterToBuffer(i,	(uint16_t)(PIN2counter / (PIN2divider ? PIN2divider : 1u)) );
				break;
			case DIGITAL_PIN2_DIVIDER:
				slave.writeRegisterToBuffer(i, PIN2divider);
				break;
		
			case DIGITAL_PIN3_COUNTER_H:
				slave.writeRegisterToBuffer(i,	(uint16_t)((PIN3counter / (PIN3divider ? PIN3divider : 1u)) >> 16) );
				break;
			case DIGITAL_PIN3_COUNTER_L:
				slave.writeRegisterToBuffer(i,	(uint16_t)(PIN3counter / (PIN3divider ? PIN3divider : 1u)) );
				break;
			case DIGITAL_PIN3_DIVIDER:
				slave.writeRegisterToBuffer(i, PIN3divider);
				break;
		
			case DIGITAL_PIN4_COUNTER_H:
				slave.writeRegisterToBuffer(i,	(uint16_t)((PIN4counter / (PIN4divider ? PIN4divider : 1u)) >> 16) );
				break;
			case DIGITAL_PIN4_COUNTER_L:
				slave.writeRegisterToBuffer(i,	(uint16_t)(PIN4counter / (PIN4divider ? PIN4divider : 1u)) );
				break;
			case DIGITAL_PIN4_DIVIDER:
				slave.writeRegisterToBuffer(i, PIN4divider);
				break;
		
			case DIGITAL_PIN5_COUNTER_H:
				slave.writeRegisterToBuffer(i, (uint16_t)((PIN5counter / (PIN5divider ? PIN5divider : 1u)) >> 16) );
				break;
			case DIGITAL_PIN5_COUNTER_L:
				slave.writeRegisterToBuffer(i,  (uint16_t)(PIN5counter / (PIN5divider ? PIN5divider : 1u)) );
				break;
			case DIGITAL_PIN5_DIVIDER:
				slave.writeRegisterToBuffer(i, PIN5divider);
				break;			
			case PCF_ADDRESS_0:
			case PCF_ADDRESS_1:
			case PCF_ADDRESS_2:
			case PCF_ADDRESS_3:
			case PCF_ADDRESS_4:
			case PCF_ADDRESS_5:
			case PCF_ADDRESS_6:
			case PCF_ADDRESS_7:
				slave.writeRegisterToBuffer(i, pcf_data[address + i - PCF_ADDRESS_0].address);
				break;
			case PCF_DIRECTION_0:
			case PCF_DIRECTION_1:
			case PCF_DIRECTION_2:
			case PCF_DIRECTION_3:
			case PCF_DIRECTION_4:
			case PCF_DIRECTION_5:
			case PCF_DIRECTION_6:
			case PCF_DIRECTION_7:
				slave.writeRegisterToBuffer(i, pcf_data[address + i - PCF_DIRECTION_0].pins_direction);
				break;
			case PCF_VALUE_0:
			case PCF_VALUE_1:
			case PCF_VALUE_2:
			case PCF_VALUE_3:
			case PCF_VALUE_4:
			case PCF_VALUE_5:
			case PCF_VALUE_6:
			case PCF_VALUE_7:
				slave.writeRegisterToBuffer(i, pcf_data[address + i - PCF_VALUE_0].pins_value);
				break;
			case SLAVE_ID_EVENT:
				slave.writeRegisterToBuffer(i, SLAVE_ID);
				break;			
			case INTERNAL_TEMPERATURE_ATMEGA:
				slave.writeRegisterToBuffer(i, getTemperature());
				break;	
			default:// musi tu zostac
				break;			
			case SOFT_VERSION:
				slave.writeRegisterToBuffer(i, SOFT_DATE);
				break;
			case USART_SPEED:
				slave.writeRegisterToBuffer(i, BAUDRATE);
				break;   
			}
		}
	return STATUS_OK;
}


/**
	Handle Force Single Coil (FC=05) and Force Multiple Coils (FC=15)
    set digital output pins (coils).

   handler functions must return void and take:
        uint8_t  fc - function code.
        uint16_t address - first register/coil address.
        uint16_t length/status - length of data / coil status.
*/

uint8_t writeCoil(uint8_t fc, uint16_t address, uint16_t length) {
	// set digital pin state(s).
	//address++;
	bool readed_status;
	bool functionSet;

	for (int i = 0; i < length; i++) {
		switch (address + i) {
			case PIN_TK1_SET:
				readed_status = slave.readCoilFromBuffer(i);
				//readed_status = !readed_status;
				if (readed_status == 0) {
					digitalWrite(PIN_TK1, HIGH);  //ustawiamy stan wysoki  na wyjsciu , aby triak się wyłączył- na odwrtot
				}else{
					digitalWrite(PIN_TK1, LOW); //ustawiamy stan niski na wyjsciu             
				}	
				
				EEPROM.put(PIN_TK1_EE * 2, readed_status);
				break;	
			case PIN_TK2_SET:
				readed_status = slave.readCoilFromBuffer(i);
				// readed_status = !readed_status;
				if (readed_status == 0) {
					digitalWrite(PIN_TK2, HIGH);
				}else{
					digitalWrite(PIN_TK2, LOW);             
				}
			
				EEPROM.put(PIN_TK2_EE * 2, readed_status);
				break;
			case PIN_TK3_SET:
				readed_status = slave.readCoilFromBuffer(i);
				if (readed_status == 0) {
					digitalWrite(PIN_TK3, HIGH);
				}else{
					digitalWrite(PIN_TK3, LOW);            
				}
							
				EEPROM.put(PIN_TK3_EE * 2, readed_status);
				break;
			case PIN_TK4_SET:
				readed_status = slave.readCoilFromBuffer(i);
				// readed_status = !readed_status;
				if (readed_status == 0) {
					digitalWrite(PIN_TK4, HIGH);
				}else{
					digitalWrite(PIN_TK4, LOW);           
				}
				//digitalWrite(PIN_TK4, readed_status);
				
				EEPROM.put(PIN_TK4_EE * 2, readed_status);
				break;
			case DIGITAL_PIN1_COUNTER_RESET:
				PIN1counter = 0;
				EEPROM.put(DIGITAL_PIN1_COUNTER_EE * 2, PIN1counter);
				break;
			case DIGITAL_PIN2_COUNTER_RESET:
				PIN2counter = 0;
				EEPROM.put(DIGITAL_PIN2_COUNTER_EE * 2, PIN2counter);
				break;
			case DIGITAL_PIN3_COUNTER_RESET:
				PIN3counter = 0;
				EEPROM.put(DIGITAL_PIN3_COUNTER_EE * 2, PIN3counter);
				break;
			case DIGITAL_PIN4_COUNTER_RESET:
				PIN4counter = 0;
				EEPROM.put(DIGITAL_PIN4_COUNTER_EE * 2, PIN4counter);
				break;
			case DIGITAL_PIN5_COUNTER_RESET:
				PIN5counter = 0;
				EEPROM.put(DIGITAL_PIN5_COUNTER_EE * 2, PIN5counter);
				break;
			case REMOVE_DS_1:
			case REMOVE_DS_2:
			case REMOVE_DS_3:
			case REMOVE_DS_4:
			case REMOVE_DS_5:
			case REMOVE_DS_6:
			case REMOVE_DS_7:
			case REMOVE_DS_8:
			case REMOVE_DS_9:
			case REMOVE_DS_10:
			case REMOVE_DS_11:
			case REMOVE_DS_12:
			case REMOVE_DS_13:
			case REMOVE_DS_14:
			case REMOVE_DS_15:
			case REMOVE_DS_16:
				functionSet = slave.readCoilFromBuffer(i);
				if (functionSet == 1){
					memset (sensor_address_array[address + i - REMOVE_DS_1], 0xFF, sizeof(sensor_address_array[address + i - REMOVE_DS_1]));
					EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);
				}
				break;
			case REMOVE_DS_ALL:
				functionSet = slave.readCoilFromBuffer(i);
				if (functionSet == 1){
					Remove_DS_all();
				}
				break;
			case FACTORY_RESET_DEVICE:
				functionSet = slave.readCoilFromBuffer(i);
				if (functionSet == 1){
					FactoryResetDevice();
				}
				break;	
			default:
				break;
		}
	}
	return STATUS_OK;
}

/**
   Handle Write Holding Register(s) (FC=06, FC=16)
   write data into eeprom.
*/
uint8_t writeHoldingRegister(uint8_t fc, uint16_t address, uint16_t length) {
	uint16_t value;
	uint16_t registerIndex;
	//address++;

	for (int i = 0; i < length; i++) {

	switch (address + i) {
		case ANALOG_OUTPUT1:
			value = slave.readRegisterFromBuffer(i);
		
			if (value <= 1000) {
				EEPROM.put(ANALOG_OUTPUT1_EE * 2, value);
				float conv_value=(float)value/1000*255;
				analogWrite(PIN_ANALOG_OUT1, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
			}
			break;
		case ANALOG_OUTPUT2:
			value = slave.readRegisterFromBuffer(i);
		
			if (value <= 1000) {
				EEPROM.put(ANALOG_OUTPUT2_EE * 2, value);
				float conv_value=(float)value/1000*255;
				analogWrite(PIN_ANALOG_OUT2, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
			}
			break;
		case DIGITAL_PIN1_DIVIDER:
			value = slave.readRegisterFromBuffer(i);
			if (value > 0 && value <= MAX_DIVIDER_VALUE) {
				PIN1divider = value;
				EEPROM.put(DIGITAL_PIN1_DIVIDER_EE * 2, value);
			}
			break;	
		case DIGITAL_PIN2_DIVIDER:
			value = slave.readRegisterFromBuffer(i);
			if (value > 0 && value <= MAX_DIVIDER_VALUE) {
				PIN2divider = value;
				EEPROM.put(DIGITAL_PIN2_DIVIDER_EE * 2, value);
			}
			break;	
		case DIGITAL_PIN3_DIVIDER:
			value = slave.readRegisterFromBuffer(i);
			if (value > 0 && value <= MAX_DIVIDER_VALUE) {
				PIN3divider = value;
				EEPROM.put(DIGITAL_PIN3_DIVIDER_EE * 2, value);
			}
			break;
		case DIGITAL_PIN4_DIVIDER:
			value = slave.readRegisterFromBuffer(i);
			if (value > 0 && value <= MAX_DIVIDER_VALUE) {
				PIN4divider = value;
				EEPROM.put(DIGITAL_PIN4_DIVIDER_EE * 2, value);
			}
			break;
		case DIGITAL_PIN5_DIVIDER:
			value = slave.readRegisterFromBuffer(i);
			if (value > 0 && value <= MAX_DIVIDER_VALUE) {
				PIN5divider = value;
				EEPROM.put(DIGITAL_PIN5_DIVIDER_EE * 2, value);
			}
			break;
	
		case PCF_DIRECTION_0:
		case PCF_DIRECTION_1:
		case PCF_DIRECTION_2:
		case PCF_DIRECTION_3:
		case PCF_DIRECTION_4:
		case PCF_DIRECTION_5:
		case PCF_DIRECTION_6:
		case PCF_DIRECTION_7:
			value = slave.readRegisterFromBuffer(i);
			pcf_data[address + i - PCF_DIRECTION_0].pins_direction = value;
			pcf8575_write((address + i - PCF_DIRECTION_0) | 0x20, value);
			EEPROM.put(PCF_ADDRESS_0_EE + (address + i - PCF_DIRECTION_0) * 5, pcf_data[(address + i - PCF_DIRECTION_0)]);
			break;
	
		case PCF_VALUE_0:
		case PCF_VALUE_1:
		case PCF_VALUE_2:
		case PCF_VALUE_3:
		case PCF_VALUE_4:
		case PCF_VALUE_5:
		case PCF_VALUE_6:
		case PCF_VALUE_7:
			value = slave.readRegisterFromBuffer(i);
			pcf_data[address + i - PCF_VALUE_0].pins_value = value;
			pcf8575_write((address + i - PCF_VALUE_0) | 0x20, value);
			EEPROM.put(PCF_ADDRESS_0_EE + (address + i - PCF_VALUE_0) * 5, pcf_data[(address + i - PCF_VALUE_0)]);
			break;
		default:
			break;
		}
	}
	return STATUS_OK;
}

//custom functions -----------------------------

//I2C/TWI success (transaction was successful).
static const uint8_t ku8TWISuccess                   = 0;
//I2C/TWI device not present (address sent, NACK received).
static const uint8_t ku8TWIDeviceNACK                = 2;
//I2C/TWI data not received (data sent, NACK received).
static const uint8_t ku8TWIDataNACK                  = 3;
//I2C/TWI other error.
static const uint8_t ku8TWIError                     = 4;

uint8_t error;
void pcf8575_write(int pcf8575_address, uint16_t dt) {
	Wire.beginTransmission(pcf8575_address);
	Wire.write(lowByte(dt));
	Wire.write(highByte(dt));
	error = Wire.endTransmission();
	if (error == ku8TWISuccess) { //okay!
	}
	else { //we have an error
	//do something here if you like
	}
}
uint8_t hi, lo;
uint16_t pcf8575_read(int pcf8575_address) {
	Wire.beginTransmission(pcf8575_address);
	error = Wire.endTransmission();
	if (error == ku8TWISuccess) { //okay!
		Wire.requestFrom(pcf8575_address, 2);
		if (Wire.available()) {
			lo = Wire.read();
			hi = Wire.read();
			return (word(hi, lo)); //joing bytes
		}
		else { //error
			return (0); //joing bytes

		//do something here if you like
		}
	}
	else { //error
		return (0); //joing bytes  
		//do something here if you like
	}
}


void ModbusConfigurationSetup(void){	

  /* register handler functions.
     into the modbus slave callback vector.
  */
	slave.cbVector[CB_READ_COILS] = readCoil; //1
//  slave.cbVector[CB_READ_DISCRETE_INPUTS] = discreteInputs; //2
	slave.cbVector[CB_WRITE_COILS] = writeCoil;
//  slave.cbVector[CB_READ_INPUT_REGISTERS] = inputRegisters;
	slave.cbVector[CB_READ_HOLDING_REGISTERS] = readHoldingRegister;
	slave.cbVector[CB_WRITE_HOLDING_REGISTERS] = writeHoldingRegister;

	//USTAWIONE NA SZTYWNO
	slave.setUnitAddress(SLAVE_ID);	//USTAWIONE NA SZTYWNO

	// uint16_t uart_speed;
	// uint16_t eepromValue;
	// bool uart_speed_corect = 0;
	// eepromValue = EepromGetWORD(UART_SPEED_EE);
	
	// for (uint8_t i = 0; i < MAXBAUD_INDEX; i++){
		// if ((eepromValue) == baudrate_tab[i]){
			// uart_speed_corect = 1;
			// uart_speed = eepromValue;
		// }
	// }
	
	// //Ustawianie prędkości serial
	// if ((uart_speed != 0xFFFF) && (uart_speed_corect == 1)){
		// // Serial.print(" ok  ");
		// // Serial.print(" baudrate  ");
		// // Serial.print((uint32_t)(uart_speed) * 100);
	// //if (uart_speed_corect == 1){	
		// // Serial1.begin(BAUDRATE);
		// // slave.begin(BAUDRATE);
		// Serial1.begin((uint32_t)(uart_speed) * 100);
		// slave.begin((uint32_t)(uart_speed) * 100);
	// } else {
		// FactorySettingDefaultValues();	
		// // Serial.print(" factory  ");
		// Serial1.begin(BAUDRATE); //USTAWIONE NA SZTYWNO
		// slave.begin(BAUDRATE);
		// setup();
	// }	
	
	
		//wylaczony zapis do eeproma 
    Serial1.begin(BAUDRATE, SERIAL_8N2); // AVERON RS485: 8 data, no parity, 2 stop bits
    slave.begin(BAUDRATE);
	
	
}




void TransmissionLedSignalizationMaintenance(void){
	/* listen for modbus commands con serial port.

     on a request, handle the request.
     if the request has a user handler function registered in cbVector.
     call the user handler function.
  */
	if  ( (millis() - timerBlink) >= timerBlinkPeriod) {
		timerBlink = millis();
		
		if (led_blink_status == HEARTBEAT) {
			if ((_softpwm_channels[0].checkval == 0) && (_softpwm_channels[0].pwmvalue == 0)) {
				SoftPWMSetFadeTime(13, 1000, 1000);
				SoftPWMSet(13, 255);
			}
			if ((_softpwm_channels[0].checkval == 255) && (_softpwm_channels[0].pwmvalue == 255)) {
				SoftPWMSetFadeTime(13, 1000, 1000);
				SoftPWMSet(13, 0);
			}
		}
		
		if (is_transmision_timer > 0) {
			is_transmision_timer--;
			led_blink_value++;
		
			if (led_blink_value >= 10) {
				SoftPWMSetFadeTime(13, 0, 0);
				led_blink_value = 0;
				if (_softpwm_channels[0].pwmvalue == 255) {
					SoftPWMSet(13, 0);
				} else {
					SoftPWMSet(13, 255);
				}
			}
		
			if (is_transmision_timer == 0) {
			led_blink_status = HEARTBEAT;
			SoftPWMSetFadeTime(13, 1000, 1000);
			SoftPWMSet(13, 0);
			}		
		}		
	}	
}



// Internal Temperature Sensor
// Example sketch for ATmega32U4 types.
// Show the temperature in degrees Celcius.
#define sbi(sfr, bit) (_SFR_BYTE(sfr) |= _BV(bit))
int getTemperature() {
	// routine provided by TCWORLD in Sparkfun forums - thank you very much TCWORLD!
	// see here for details: http://forum.sparkfun.com/viewtopic.php?f=32&t=32433
	ADMUX = 0b11000111;                  // set the adc to compare the internal temp sensor against
	ADCSRB |= (1 << MUX5);               // the 2.56v internal reference (datasheet section 24.6)
	delay(5);                            // wait a moment for the adc to settle
	sbi(ADCSRA, ADSC);                   // initiate the first conversion - this one is junk as per datasheet
	while (bit_is_set(ADCSRA, ADSC));    // wait for the conversion to finish
	delay(5);                            // another little extra pause just in case
	sbi(ADCSRA, ADSC);                   // initiate the second conversion - this is the good one
	while (bit_is_set(ADCSRA, ADSC));    // wait for the conversion to finish
	byte low  = ADCL;                    // read the low byte
	byte high = ADCH;                    // read the high byte
	int temperature = (high << 8) | low;     // result is the absolute temperature in Kelvin * i think *
	temperature = temperature - 273;     // subtract 273 to get the degrees C
	//  temperature = temperature * 18;      // times by 90 & divide by 5 (.1 precision without floats)
	//  temperature = temperature + 320;     // then add 320 to get degrees F x 10
	//  temperature = temperature / 10;      // then divide by 10 to get degrees F
	temperature = temperature * 10;      // na potrzeby LSP_INT
	return temperature;
}

inline void FactoryResetDevice(void){//Default values for each  register
	uint16_t eepromValue;
  	 
	EEPROM.put(PIN_TK1_EE * 2, 0);	
	EEPROM.put(PIN_TK2_EE * 2, 0);
	EEPROM.put(PIN_TK3_EE * 2, 0);
	EEPROM.put(PIN_TK4_EE * 2, 0);	
	EEPROM.put(ANALOG_OUTPUT1_EE * 2, 0);
	EEPROM.put(ANALOG_OUTPUT2_EE * 2, 0);
	EEPROM.put(DIGITAL_PIN1_COUNTER_EE * 2, 0);
	EEPROM.put(DIGITAL_PIN2_COUNTER_EE * 2, 0);
	EEPROM.put(DIGITAL_PIN3_COUNTER_EE * 2, 0);
	EEPROM.put(DIGITAL_PIN4_COUNTER_EE * 2, 0);
	EEPROM.put(DIGITAL_PIN5_COUNTER_EE * 2, 0); 	
	EEPROM.put(DIGITAL_PIN1_DIVIDER_EE * 2, 1);
	EEPROM.put(DIGITAL_PIN2_DIVIDER_EE * 2, 1);
	EEPROM.put(DIGITAL_PIN3_DIVIDER_EE * 2, 1);
	EEPROM.put(DIGITAL_PIN4_DIVIDER_EE * 2, 1);
	EEPROM.put(DIGITAL_PIN5_DIVIDER_EE * 2, 1);
	//setup();
	
	//TRIAC
  	EEPROM.get(PIN_TK1_EE * 2, eepromValue);        
	if (eepromValue == 0) {
		digitalWrite(PIN_TK1, HIGH);//ustawiamy stan wysoki na wyjsciu   aby triak się wyłączył
	}else{
		digitalWrite(PIN_TK1, LOW); //ustawiamy stan niski  na wyjsciu        
	}
	EEPROM.get(PIN_TK2_EE * 2, eepromValue);        
	if (eepromValue == 0) {
		digitalWrite(PIN_TK2, HIGH);
	}else{
		digitalWrite(PIN_TK2, LOW); //			
	}
	EEPROM.get(PIN_TK3_EE * 2, eepromValue);        
	if (eepromValue == 0){
		digitalWrite(PIN_TK3, HIGH);
	}else{
		digitalWrite(PIN_TK3, LOW); 
	}
	EEPROM.get(PIN_TK4_EE * 2, eepromValue);        
	if (eepromValue == 0) {
		digitalWrite(PIN_TK4, HIGH);  
	}else{
		digitalWrite(PIN_TK4, LOW);           
	}
	//ANALOG_OUTPUT
	EEPROM.get(ANALOG_OUTPUT1_EE * 2, eepromValue);
	if (eepromValue <= 1000) {
		float conv_value=(float)eepromValue/1000*255;
		analogWrite(PIN_ANALOG_OUT1, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
	}else{
		analogWrite(PIN_ANALOG_OUT1, 0); //Generujemy sygnał o zadanym wypełnieniu              
	}
	EEPROM.get(ANALOG_OUTPUT2_EE * 2, eepromValue);
	if (eepromValue <= 1000) {
		float conv_value=(float)eepromValue/1000*255;
		analogWrite(PIN_ANALOG_OUT2, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
	}else{
		analogWrite(PIN_ANALOG_OUT2, 0); //Generujemy sygnał o zadanym wypełnieniu              
	}

	EEPROM.get(DIGITAL_PIN1_COUNTER_EE * 2, PIN1counter);
	EEPROM.get(DIGITAL_PIN2_COUNTER_EE * 2, PIN2counter);
	EEPROM.get(DIGITAL_PIN3_COUNTER_EE * 2, PIN3counter);
	EEPROM.get(DIGITAL_PIN4_COUNTER_EE * 2, PIN4counter);
	EEPROM.get(DIGITAL_PIN5_COUNTER_EE * 2, PIN5counter);

	EEPROM.get(DIGITAL_PIN1_DIVIDER_EE * 2, PIN1divider);
	EEPROM.get(DIGITAL_PIN2_DIVIDER_EE * 2, PIN2divider);
	EEPROM.get(DIGITAL_PIN3_DIVIDER_EE * 2, PIN3divider);
	EEPROM.get(DIGITAL_PIN4_DIVIDER_EE * 2, PIN4divider);
	EEPROM.get(DIGITAL_PIN5_DIVIDER_EE * 2, PIN5divider);
	
	Refresh_DS_all();	
}
