/*
    Kontroler modbus,
    Sterowanie transceiver PIN4
    ID tymczasowo stale, przepiac na dipswitch
    BR 9600 8 none
*/
#warning dodac szerszy zakres dla IO po I2C

#include <EEPROM.h>
#include "src/ModbusSlave.h"
#include "src/definitions.h"
#include "src/addresses.h"
#include <DallasTemperature.h>
#include <Wire.h>
#include "src/SoftPWM.h"
#include "src/inputs_handler.h"
#include "modbus_demo.h"
#include <PID_v1.h>

/* slave id = 1, control-pin = 8, baud = 9600
*/
#define CTRL_PIN 4
#define BAUDRATE 9600
#define SOFT_DATE  3119


#define PIN_MODE_INPUT 0
#define PIN_MODE_OUTPUT 1

//temp variable
#define DEFAULT_ID 35
volatile uint8_t SLAVE_ID = DEFAULT_ID;

int slave_response = 0;
bool d1;
bool d2;
bool d3;
bool d4;
bool d5;


//Define Variables we'll be connecting to
double Setpoint, Input, Output;

//Define the aggressive and conservative Tuning Parameters
double consKp = 0.1, consKi = 0.1, consKd = 0.1;


uint16_t PID_IN_SOURCE = 0xFFFF, PID_SETPOINT_SOURCE = 0xFFFF, PID_OUT_SOURCE = 0xFFFF;


//Specify the links and initial tuning parameters
PID myPID(&Input, &Output, &Setpoint, consKp, consKi, consKd, DIRECT);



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
volatile unsigned long timer_ms100 = 0;
volatile uint8_t led_blink_status = 0;
volatile uint8_t led_blink_value = 0;
extern softPWMChannel _softpwm_channels[SOFTPWM_MAXCHANNELS];

OneWire oneWire(12); //Podłączenie do A5
DallasTemperature sensors(&oneWire); //Przekazania informacji do biblioteki

volatile unsigned long ds_read_timer = 0;
volatile unsigned long ds_timer_val = 1000;
DeviceAddress tempDeviceAddress;
DeviceAddress sensor_address_array[16];
#define MAXBAUD_INDEX 8
uint32_t baudrate_tab[MAXBAUD_INDEX] = { 12, 24, 48, 96, 192, 384, 576, 1152 }; //*100

/**
    Modbus object declaration.
*/
Modbus slave(Serial1, SLAVE_ID, CTRL_PIN);

void setup(void) {
  //  uint16_t pinIndex;
  uint16_t eepromValue;
  //
  //  /* set pins for mode.
  //  */
  //  for (pinIndex = 3; pinIndex < 14; pinIndex++) {
  //    // get one 16bit register from eeprom
  //    EEPROM.get(pinIndex * 2, eepromValue);
  //
  //    // use the register value to set pin mode.
  //    switch (eepromValue) {
  //      case PIN_MODE_INPUT:
  //        pinMode(pinIndex, INPUT);
  //        break;
  //      case PIN_MODE_OUTPUT:
  //        pinMode(pinIndex, OUTPUT);
  //        break;
  //    }
  //  }
  myPID.SetMode(AUTOMATIC);
  SoftPWMBegin();


  //  pinMode(PIN_TK1, OUTPUT);
  //  pinMode(PIN_TK2, OUTPUT);
  //  pinMode(PIN_TK3, OUTPUT);
  //  pinMode(PIN_TK4, OUTPUT);



  //    SoftPWMSet(PIN_TK2, 0);
  //    SoftPWMSet(PIN_TK3, 0);
  //    SoftPWMSet(PIN_TK4, 0);
  //  pinMode(LED_BUILTIN, OUTPUT);
  //digitalWrite(LED_BUILTIN, 1);
  //    SoftPWMSet(LED_BUILTIN, 0);
  //   SoftPWMSetFadeTime(ALL, 0, 0);

  SoftPWMSet(13, 0);

  SoftPWMSetFadeTime(13, 1000, 1000);

  // RS485 control pin must be output
  pinMode(CTRL_PIN, OUTPUT);

  //DIGITAL PIN CFG
  pinMode(DIGITAL_PIN1, INPUT);
  pinMode(DIGITAL_PIN2, INPUT);
  pinMode(DIGITAL_PIN3, INPUT);
  pinMode(DIGITAL_PIN4, INPUT);
  pinMode(DIGITAL_PIN5, INPUT);





  pinMode(PIN_ANALOG_OUT1, OUTPUT);//Konfiguracja pinu jako wyjścia
  pinMode(PIN_ANALOG_OUT2, OUTPUT);//Konfiguracja pinu jako wyjścia

  pinMode(PIN_ANALOG_IN1, INPUT);//Konfiguracja pinu jako wyjścia
  pinMode(PIN_ANALOG_IN2, INPUT);//Konfiguracja pinu jako wyjścia




  //  EEPROM.get(PIN_TK1_EE * 2, eepromValue);
  //  SoftPWMSet(PIN_TK1, eepromValue);
  //  EEPROM.get(PIN_TK2_EE * 2, eepromValue);
  //  SoftPWMSet(PIN_TK2, eepromValue);
  //  EEPROM.get(PIN_TK3_EE * 2, eepromValue);
  //  SoftPWMSet(PIN_TK3, eepromValue);
  //  EEPROM.get(PIN_TK4_EE * 2, eepromValue);
  //  SoftPWMSet(PIN_TK4, eepromValue);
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


float conv_value;
  EEPROM.get(DIGITAL_OUTPUT_PWM_1_EE * 2, eepromValue);
  conv_value=(float)eepromValue/1000*255;
  SoftPWMSet(PIN_TK1, (int)conv_value);

  EEPROM.get(DIGITAL_OUTPUT_PWM_2_EE * 2, eepromValue);
  conv_value=(float)eepromValue/1000*255;
  SoftPWMSet(PIN_TK2, (int)conv_value);

  EEPROM.get(DIGITAL_OUTPUT_PWM_3_EE * 2, eepromValue);
  conv_value=(float)eepromValue/1000*255;
  SoftPWMSet(PIN_TK3, (int)conv_value);

  EEPROM.get(DIGITAL_OUTPUT_PWM_4_EE * 2, eepromValue);
  conv_value=(float)eepromValue/1000*255;
  SoftPWMSet(PIN_TK4, (int)conv_value);


//  EEPROM.get(DIGITAL_OUTPUT_PWM_2_EE * 2, eepromValue);
//  SoftPWMSet(PIN_TK2, eepromValue);
//  EEPROM.get(DIGITAL_OUTPUT_PWM_3_EE * 2, eepromValue);
//  SoftPWMSet(PIN_TK3, eepromValue);
//  EEPROM.get(DIGITAL_OUTPUT_PWM_4_EE * 2, eepromValue);
//  SoftPWMSet(PIN_TK4, eepromValue);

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

  if (PIN1divider == 0 || PIN1divider >= 10000) {
    PIN1divider = 1;
    EEPROM.put(DIGITAL_PIN1_DIVIDER_EE * 2, PIN1divider);
  }

  if (PIN2divider == 0 || PIN2divider >= 10000) {
    PIN2divider = 1;
    EEPROM.put(DIGITAL_PIN2_DIVIDER_EE * 2, PIN2divider);
  }

  if (PIN3divider == 0 || PIN3divider >= 10000) {
    PIN3divider = 1;
    EEPROM.put(DIGITAL_PIN3_DIVIDER_EE * 2, PIN3divider);
  }

  if (PIN4divider == 0 || PIN4divider >= 10000) {
    PIN4divider = 1;
    EEPROM.put(DIGITAL_PIN4_DIVIDER_EE * 2, PIN4divider);
  }

  if (PIN5divider == 0 || PIN5divider >= 10000) {
    PIN5divider = 1;
    EEPROM.put(DIGITAL_PIN5_DIVIDER_EE * 2, PIN5divider);
  }
  /* register handler functions.
     into the modbus slave callback vector.
  */
  slave.cbVector[CB_READ_COILS] = readCoil; //1
//  slave.cbVector[CB_READ_DISCRETE_INPUTS] = discreteInputs; //2
  slave.cbVector[CB_WRITE_COILS] = writeCOILS;
//  slave.cbVector[CB_READ_INPUT_REGISTERS] = InputRegisters;
  slave.cbVector[CB_READ_HOLDING_REGISTERS] = HoldingRegister;
  slave.cbVector[CB_WRITE_HOLDING_REGISTERS] = writeHoldingRegister;

  EEPROM.get(SLAVE_ID_EE, SLAVE_ID);
  if (SLAVE_ID < 250) {
    slave.setUnitAddress(SLAVE_ID);
  }else{
	 SLAVE_ID=DEFAULT_ID;
     slave.setUnitAddress(SLAVE_ID);  
  }
  
  
  // set Serial and slave at baud 9600.
  //  Serial1.begin( BAUDRATE );
  Serial.begin( 115200 );
  // while (!Serial) ;
  //  slave.begin( BAUDRATE );
  int i;
  sensors.begin(); //Inicjalizacja czujnikow

  memset (sensor_address_array, 0xFF, sizeof(sensor_address_array));
  EEPROM.get(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);

  Serial.print("SLAVE_ID: ");
  Serial.println(SLAVE_ID);

  Serial.print("wykryto: ");
  Serial.println(sensors.getDeviceCount());
  //	  Serial.println(sensor_address_array[0][0]);
  for (i = 0; i < sensors.getDeviceCount(); i++) {

    uint8_t whole_FF = 0;
    uint8_t first_free = 0xFF;
    bool ds_added = 1;
    Serial.print("czujnik: ");
    Serial.println(i);
    Serial.print("d: ");
    Serial.println(ds_added);
    sensors.getAddress(tempDeviceAddress, i);
    for (int k = 0; k <= 15; k++) { //szukanie wolnego miejsca i czy ten czujnij nie byl juz dodawany w tablicy adresow
      Serial.println(k);
      ds_added = 1; //ds nie dodany

      for (int j = 0; j <= 7; j++) {
        if ( (tempDeviceAddress[j] != sensor_address_array[k][j]) ) {
          ds_added = 0; //ds nie dodany
          Serial.print("nie dodany ");
          Serial.print(tempDeviceAddress[j]);
          Serial.print(" ");
          Serial.println(sensor_address_array[k][j]);
        }
        if (sensor_address_array[k][j] == 0xFF) {
          whole_FF++;
        }
      }
      if (whole_FF == 8 && first_free == 0xFF) { //wolna przestrzen w tablicy
        first_free = k;
        Serial.print("nie dodany ");
        Serial.println(first_free);
      }
      whole_FF = 0;

      if (ds_added == 1) { //czujnik byl juz dodany
        Serial.println("czujnik byl dodany");
        break;
      }


    }
    if (ds_added == 0 && first_free != 0xFF) {
      Serial.println("zapis nowego czujnika");
      memcpy(sensor_address_array[first_free], tempDeviceAddress, sizeof tempDeviceAddress);
      first_free = 0xFF;
    }

    //	  sensor_address_array[i]=tempDeviceAddress;
    //for (int k=0; k<=7; k++){
    //	  	  Serial.print(sensor_address_array[i][k]);
    //}
    //	  	  Serial.println();
  }

  EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);

//wylaczony zapis do eeproma 
  if (EEPROM.get(UART_SPEED_EE * 2, eepromValue) != 0xFFFF) {
    Serial1.begin( eepromValue * 100);
    slave.begin( eepromValue * 100);

  } else {
//
//    for (i = 0; i < MAXBAUD_INDEX; i++) {
//      timer_ms100 = millis();
//      Serial1.begin( baudrate_tab[i] * 100);
//      slave.begin( baudrate_tab[i] * 100);
//      valid_frame = false;
//      while  ( ((millis() - timer_ms100) <= 1000) && (valid_frame == 0)) {
//        slave.poll();
//      }
//      Serial.println(millis());
//      Serial.println(timer_ms100);
//      Serial.println(valid_frame);
//      Serial.println(baudrate_tab[i] * 100);
//      Serial.println(sizeof(baudrate_tab));
//      Serial.println(i);
//      delay(1000);
//      if (valid_frame) {
//        EEPROM.put(UART_SPEED_EE * 2, baudrate_tab[i]);
//        Serial.println("ustawilem predkosc");
//        break;
//      }
//
//    }
//    if (valid_frame == false ) {
//
      Serial.println("nie znalazlem predkosci ustawiam 9600");
      Serial1.begin(9600);
      slave.begin(9600);
    }
//  }
  Wire.begin();


  for (i = 0; i <= 7; i++) {


    EEPROM.get(DIGITAL_PIN5_DIVIDER_EE * 2, pcf_data[i]);

    Wire.beginTransmission(i | 0x20);
    if (Wire.endTransmission() == 0) { //okay!

      Serial.print("znalazlem adres: ");
      Serial.println(i);
      pcf_data[i].address = i;
      pcf8575_write(i | 0x20, pcf_data[i].pins_direction);
      pcf8575_write(i | 0x20, pcf_data[i].pins_value);
    } else {
      pcf_data[i].address = 0xFF;

    }
    EEPROM.put(PCF_ADDRESS_0_EE + i * 5, pcf_data[i]);
  }


  //  dataSend = word(B00000000,B00000000); //turn every pin to input
  //  pcf8575_write(dataSend); //turn the pcf8575 pins to input


}

void loop() {
  /* listen for modbus commands con serial port.

     on a request, handle the request.
     if the request has a user handler function registered in cbVector.
     call the user handler function.
  */
  //    SoftPWMSet(LED_BUILTIN, 255);
  //  // Wait for the fade-up and some extra delay.
  //  delay(1050);
  //  SoftPWMSet(LED_BUILTIN, 125);
  //  // Wait for the fade-up and some extra delay.
  //  delay(1050);
  //  // Turn off WLED
  //  SoftPWMSet(LED_BUILTIN, 0);
  //  // Wait for the fade-down, and some extra delay.
  //  delay(1050);
  //digitalWrite(LED_BUILTIN, 1);
  //digitalWrite(LED_BUILTIN, 0);
  // Turn on WLED
  //  SoftPWMSet(13, 255);
  //  delay(1000);
  //  SoftPWMSet(13, 0);
  //  delay(1000);

  //  Input = analogRead(PIN_INPUT);

  //  double gap = abs(Setpoint-Input); //distance away from setpoint
  //  if (gap < 10)
  //  {  //we're close to setpoint, use conservative tuning parameters
  if (PID_IN_SOURCE <= 15) {
    Input = sensors.getAddress(tempDeviceAddress, PID_IN_SOURCE);
    //    Setpoint = sensors.getAddress(tempDeviceAddress, PID_SETPOINT_SOURCE);
  }
  if (PID_SETPOINT_SOURCE == 1 ) {
    Setpoint =  analogRead(PIN_ANALOG_IN1) / 2.55;
  } else if (PID_SETPOINT_SOURCE == 2 ) {
    Setpoint =  analogRead(PIN_ANALOG_IN2) / 2.55;
  }

  myPID.SetTunings(consKp, consKi, consKd);
  myPID.Compute();

  double gap = abs(Setpoint - Input); //distance away from setpoint
  if (gap) {
    if (PID_OUT_SOURCE == 0) { //wyjscie cyfrowe D0
      digitalWrite(PIN_TK1, 1);
    } else if (PID_OUT_SOURCE == 1) { //wyjscie cyfrowe D1
      digitalWrite(PIN_TK2, 1);
    }
    else if (PID_OUT_SOURCE == 2) { //wyjscie cyfrowe D2
      digitalWrite(PIN_TK3, 1);
    }
    else if (PID_OUT_SOURCE == 3) { //wyjscie cyfrowe D3
      digitalWrite(PIN_TK4, 1);
    }
  } else {
    if (PID_OUT_SOURCE == 0) { //wyjscie cyfrowe D0
      digitalWrite(PIN_TK1, 0);
    } else if (PID_OUT_SOURCE == 1) { //wyjscie cyfrowe D1
      digitalWrite(PIN_TK2, 0);
    }
    else if (PID_OUT_SOURCE == 2) { //wyjscie cyfrowe D2
      digitalWrite(PIN_TK3, 0);
    }
    else if (PID_OUT_SOURCE == 3) { //wyjscie cyfrowe D3
      digitalWrite(PIN_TK4, 0);
    }

  }
  if (PID_OUT_SOURCE == 4) {
    analogWrite(PIN_ANALOG_OUT1, Output);
  }
  if (PID_OUT_SOURCE == 5) {
    analogWrite(PIN_ANALOG_OUT2, Output);
  }


  //  }
  //  else
  //  {
  //     //we're far from setpoint, use aggressive tuning parameters
  //     myPID.SetTunings(aggKp, aggKi, aggKd);
  //  }




  if  ( (millis() - timer_ms100) >= 100) {
    timer_ms100 = millis();

    if (led_blink_status == HEARTBEAT) {
      if ((_softpwm_channels[0].checkval == 0) && (_softpwm_channels[0].pwmvalue == 0)) {
        SoftPWMSetFadeTime(13, 1000, 1000);
        SoftPWMSet(13, 255);
        //        Serial.println("val=0");
      }
      if ((_softpwm_channels[0].checkval == 255) && (_softpwm_channels[0].pwmvalue == 255)) {
        SoftPWMSetFadeTime(13, 1000, 1000);
        SoftPWMSet(13, 0);
        //        Serial.println("val=255");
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
        Serial.println("HB");
        SoftPWMSetFadeTime(13, 1000, 1000);
        SoftPWMSet(13, 0);
      }

    }

  }


  DIGITAL_ALL_reading(); //odczyt wejsc z debounce
  slave.poll();

  if  ( (millis() - ds_read_timer) >= ds_timer_val) { // ewentualny zapis do eeproma
    //I2C
    //    dataReceive = pcf8575_read(); //read the pcf8575 pins
    //  Serial.print("Read, ");
    //  Serial.println(~dataReceive,BIN); //~ inverses the results, this removes the ambiguity of leading zero
    /*
      Read, 1111111111111101 - p1 pressed
      Read, 1111111111111011 - p2 pressed
      Read, 1111111111110111 - p3 pressed
    */
    //  Serial.println("----------------------");
    //I2C


    ds_read_timer = millis();
    //    sensors.requestTemperatures(); //get temperature value
    sensors.setWaitForConversion(false);  // makes it async
    sensors.requestTemperatures();
    sensors.setWaitForConversion(true);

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
  Serial.println("readCoil 1");

bool read_input;
  bool value;
  //chwilow zwracam zera
  for (int i = 0; i < length; i++) {

    switch (address + i) {
      case PIN_TK1_SET:
        //        EEPROM.get(PIN_TK1_EE * 2, value);
        slave.writeCoilToBuffer(i, 0);
        break;
      case PIN_TK2_SET:
        //        EEPROM.get(PIN_TK2_EE * 2, value);
        slave.writeCoilToBuffer(i, 0);
        break;
      case PIN_TK3_SET:
        //        EEPROM.get(PIN_TK3_EE * 2, value);
        slave.writeCoilToBuffer(i, 0);
        break;
      case PIN_TK4_SET:
        //        EEPROM.get(PIN_TK4_EE * 2, value);
        slave.writeCoilToBuffer(i, 0);
        break;
		
      case DIGITAL_PIN1_STAT:
        //  Serial.println("wpadlo");
        read_input = digitalRead(DIGITAL_PIN1);
        read_input = !read_input;
        slave.writeCoilToBuffer(i, read_input);
        Serial.print("D1: ");
        Serial.print(read_input);
        break;

      case DIGITAL_PIN2_STAT:
        read_input = digitalRead(DIGITAL_PIN2);
        read_input = !read_input;
        slave.writeCoilToBuffer(i, read_input);
        Serial.print("D2: ");
        Serial.print(read_input);
        break;

      case DIGITAL_PIN3_STAT:
        read_input = digitalRead(DIGITAL_PIN3);
        read_input = !read_input;
        slave.writeCoilToBuffer(i, read_input);
        Serial.print("D3: ");
        Serial.print(read_input);
        break;

      case DIGITAL_PIN4_STAT:
        read_input = digitalRead(DIGITAL_PIN4);
        read_input = !read_input;
        slave.writeCoilToBuffer(i, read_input);
        Serial.print("D4: ");
        Serial.print(read_input);
        break;

      case DIGITAL_PIN5_STAT:
        read_input = digitalRead(DIGITAL_PIN5);
        read_input = !read_input;
        slave.writeCoilToBuffer(i, read_input);
        Serial.print("D5: ");
        Serial.println(read_input);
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
uint8_t HoldingRegister(uint8_t fc, uint16_t address, uint16_t length) {
  uint16_t eepromValue;
  //address++;
  Serial.println("HoldingRegister 3 ");
  Serial.println(address);

  // read program memory.
  for (int i = 0; i < length; i++) {

    switch (address + i) {


      case DS_ROMCODE_SENSOR1_0:
      case DS_ROMCODE_SENSOR1_1:
      case DS_ROMCODE_SENSOR1_2:
      case DS_ROMCODE_SENSOR2_0:
      case DS_ROMCODE_SENSOR2_1:
      case DS_ROMCODE_SENSOR2_2:
      case DS_ROMCODE_SENSOR3_0:
      case DS_ROMCODE_SENSOR3_1:
      case DS_ROMCODE_SENSOR3_2:
      case DS_ROMCODE_SENSOR4_0:
      case DS_ROMCODE_SENSOR4_1:
      case DS_ROMCODE_SENSOR4_2:
      case DS_ROMCODE_SENSOR5_0:
      case DS_ROMCODE_SENSOR5_1:
      case DS_ROMCODE_SENSOR5_2:
      case DS_ROMCODE_SENSOR6_0:
      case DS_ROMCODE_SENSOR6_1:
      case DS_ROMCODE_SENSOR6_2:
      case DS_ROMCODE_SENSOR7_0:
      case DS_ROMCODE_SENSOR7_1:
      case DS_ROMCODE_SENSOR7_2:
      case DS_ROMCODE_SENSOR8_0:
      case DS_ROMCODE_SENSOR8_1:
      case DS_ROMCODE_SENSOR8_2:
      case DS_ROMCODE_SENSOR9_0:
      case DS_ROMCODE_SENSOR9_1:
      case DS_ROMCODE_SENSOR9_2:
      case DS_ROMCODE_SENSOR10_0:
      case DS_ROMCODE_SENSOR10_1:
      case DS_ROMCODE_SENSOR10_2:
      case DS_ROMCODE_SENSOR11_0:
      case DS_ROMCODE_SENSOR11_1:
      case DS_ROMCODE_SENSOR11_2:
      case DS_ROMCODE_SENSOR12_0:
      case DS_ROMCODE_SENSOR12_1:
      case DS_ROMCODE_SENSOR12_2:
      case DS_ROMCODE_SENSOR13_0:
      case DS_ROMCODE_SENSOR13_1:
      case DS_ROMCODE_SENSOR13_2:
      case DS_ROMCODE_SENSOR14_0:
      case DS_ROMCODE_SENSOR14_1:
      case DS_ROMCODE_SENSOR14_2:
      case DS_ROMCODE_SENSOR15_0:
      case DS_ROMCODE_SENSOR15_1:
      case DS_ROMCODE_SENSOR15_2:
      case DS_ROMCODE_SENSOR16_0:
      case DS_ROMCODE_SENSOR16_1:
      case DS_ROMCODE_SENSOR16_2:
        uint16_t temp_romcode;
        uint8_t temp_array_address;
        temp_array_address = (address + i - DS_ROMCODE_SENSOR1_0) / 3;

        switch ((address + i - DS_ROMCODE_SENSOR1_0) % 3) {
          case 0:
            temp_romcode = (sensor_address_array[temp_array_address][0]) | ((sensor_address_array[temp_array_address][1]) << 8);
            break;
          case 1:
            temp_romcode = (sensor_address_array[temp_array_address][2]) | ((sensor_address_array[temp_array_address][3]) << 8);
            break;
          case 2:
            temp_romcode = (sensor_address_array[temp_array_address][4]) | ((sensor_address_array[temp_array_address][5]) << 8);
            break;

          default:
            temp_romcode = 0xFFFF;
            break;

        }
        //        sensors.getAddress(tempDeviceAddress, 0);
        slave.writeRegisterToBuffer(i, temp_romcode);
        //       Serial.print("DS_SENSOR1_converted: ");
        //       Serial.println(sensors.getTempCByIndex(0));
        //       Serial.print("DS_SENSOR1_raw: ");
        //       Serial.println(sensors.getTemp(tempDeviceAddress));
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
        //        sensors.getAddress(tempDeviceAddress, 0);

        Serial.println(address + i - DS_SENSOR1);
//        Serial.println((uint16_t)(sensors.getTemp(sensor_address_array[address + i - DS_SENSOR1])));
        if ((sensors.getTemp(sensor_address_array[address + i - DS_SENSOR1])) != 0xE480) {
          slave.writeRegisterToBuffer(i, (uint16_t)(sensors.getTemp(sensor_address_array[address + i - DS_SENSOR1]) / 16));
        } else {
          slave.writeRegisterToBuffer(i, 0xFFFF);
        }

//        Serial.print("DS_SENSOR1_converted: ");
//        Serial.println(sensors.getTempCByIndex(0));
//        Serial.print("DS_SENSOR1_raw: ");
//        Serial.println(sensors.getTemp(tempDeviceAddress));
        //Wyswietlenie informacji
        break;
      case ANALOG_OUTPUT1:
        EEPROM.get(ANALOG_OUTPUT1_EE * 2, eepromValue);
        Serial.print("AO1 ");        
//        Serial.println((int)eepromValue/256*1000);                
        slave.writeRegisterToBuffer(i, eepromValue);
        break;
      case ANALOG_OUTPUT2:
        EEPROM.get(ANALOG_OUTPUT2_EE * 2, eepromValue);
        Serial.print("AO2 ");        
//        Serial.println((int)eepromValue/256*1000);                
        slave.writeRegisterToBuffer(i, eepromValue);
        break;
      case ANALOG_INPUT1:
        slave.writeRegisterToBuffer(i, analogRead(PIN_ANALOG_IN1));
        break;
      case ANALOG_INPUT2:
        slave.writeRegisterToBuffer(i, analogRead(PIN_ANALOG_IN2));
        break;
      case DIGITAL_OUTPUT_PWM_1:
//        Serial.println("PWM_1_EE");
        EEPROM.get(DIGITAL_OUTPUT_PWM_1_EE * 2, eepromValue);
        slave.writeRegisterToBuffer(i, eepromValue);
        break;
      case DIGITAL_OUTPUT_PWM_2:
        EEPROM.get(DIGITAL_OUTPUT_PWM_2_EE * 2, eepromValue);
        slave.writeRegisterToBuffer(i, eepromValue);

        break;

      case DIGITAL_OUTPUT_PWM_3:
        EEPROM.get(DIGITAL_OUTPUT_PWM_3_EE * 2, eepromValue);
        slave.writeRegisterToBuffer(i, eepromValue);

        break;
      case DIGITAL_OUTPUT_PWM_4:
        EEPROM.get(DIGITAL_OUTPUT_PWM_4_EE * 2, eepromValue);
        slave.writeRegisterToBuffer(i, eepromValue);

        break;

      case DIGITAL_PIN1_COUNTER_H:
        slave.writeRegisterToBuffer(i, (((int)(PIN1counter / PIN1divider) >> 16) & 0xFFFF) );
        break;
      case DIGITAL_PIN1_COUNTER_L:
        slave.writeRegisterToBuffer(i, ((int)(PIN1counter / PIN1divider) & 0xFFFF) );
        break;
      case DIGITAL_PIN1_DIVIDER:
        slave.writeRegisterToBuffer(i, PIN1divider);
        break;

      case DIGITAL_PIN2_COUNTER_H:
        slave.writeRegisterToBuffer(i, ( (PIN2counter >> 16) & 0xFFFF) );
        break;
      case DIGITAL_PIN2_COUNTER_L:
        slave.writeRegisterToBuffer(i, (PIN2counter & 0xFFFF) );
        break;
      case DIGITAL_PIN2_DIVIDER:
        slave.writeRegisterToBuffer(i, PIN2divider);
        break;

      case DIGITAL_PIN3_COUNTER_H:
        slave.writeRegisterToBuffer(i, ( (PIN3counter >> 16) & 0xFFFF) );
        break;
      case DIGITAL_PIN3_COUNTER_L:
        slave.writeRegisterToBuffer(i, (PIN3counter & 0xFFFF) );
        break;
      case DIGITAL_PIN3_DIVIDER:
        slave.writeRegisterToBuffer(i, PIN3divider);
        break;

      case DIGITAL_PIN4_COUNTER_H:
        slave.writeRegisterToBuffer(i, ( (PIN4counter >> 16) & 0xFFFF) );
        break;
      case DIGITAL_PIN4_COUNTER_L:
        slave.writeRegisterToBuffer(i, (PIN4counter & 0xFFFF) );
        break;
      case DIGITAL_PIN4_DIVIDER:
        slave.writeRegisterToBuffer(i, PIN4divider);
        break;

      case DIGITAL_PIN5_COUNTER_H:
        slave.writeRegisterToBuffer(i, ( (PIN5counter >> 16) & 0xFFFF) );
        break;
      case DIGITAL_PIN5_COUNTER_L:
        slave.writeRegisterToBuffer(i, (PIN5counter & 0xFFFF) );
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
 //       Serial.println("PCF");
 //       Serial.println(address + i - PCF_ADDRESS_0);
 //       Serial.println(pcf_data[address + i - PCF_ADDRESS_0].address);
 //       Serial.println(pcf_data[address + i - PCF_ADDRESS_0].pins_direction);
 //       Serial.println(pcf_data[address + i - PCF_ADDRESS_0].pins_value);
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

      case PID_IN_SOURCE_EVENT:
        slave.writeRegisterToBuffer(i, PID_IN_SOURCE);
        break;
      case PID_SETPOINT_SOURCE_EVENT:
        slave.writeRegisterToBuffer(i, PID_SETPOINT_SOURCE);
        break;
      case PID_OUT_SOURCE_EVENT:
        slave.writeRegisterToBuffer(i, PID_OUT_SOURCE);
        break;
      case PID_IN_VALUE:
        slave.writeRegisterToBuffer(i, Input);
//        Serial.print("Input: ");
//        Serial.println(Input);

        break;
      case PID_SETPOINT_VALUE:
//        Serial.print("Setpoint: ");
//        Serial.println(Setpoint);

        slave.writeRegisterToBuffer(i, Setpoint);
        break;
      case PID_OUT_VALUE:
//        Serial.print("output: ");
//        Serial.println(Output);
        slave.writeRegisterToBuffer(i, (uint16_t)(Output / 2.55));
        break;
      case PID_DERIVATIVEGAIN:
        slave.writeRegisterToBuffer(i, consKd * 100);
        break;
      case PID_INTEGRALGAIN:
        slave.writeRegisterToBuffer(i, consKi * 100);
        break;
      case PID_PROPORTIONALGAIN:
        slave.writeRegisterToBuffer(i, consKp * 100);
        break;
//      case PID_INITIALVALUEOUT:
//        break;
      case SLAVE_ID_EVENT:
        slave.writeRegisterToBuffer(i, SLAVE_ID);
        break;
      default:
        break;
		
		
      case SOFT_VERSION:
//        Serial.println("softdate");
        slave.writeRegisterToBuffer(i, SOFT_DATE);
        break;
      case USART_SPEED:
        EEPROM.get(UART_SPEED_EE * 2, eepromValue);
        slave.writeRegisterToBuffer(i, eepromValue * 10);
        break;
		
    }

  }

  return STATUS_OK;
}


//   Handle Force Single Coil (FC=05) and Force Multiple Coils (FC=15)
//   set digital output pins (coils).
//


uint8_t writeCOILS(uint8_t fc, uint16_t address, uint16_t length) {
  // set digital pin state(s).
  //address++;
  bool readed_status;
  Serial.print("WRITE COILS 5 ");
  Serial.println(address);

  for (int i = 0; i < length; i++) {

    switch (address + i) {
      case PIN_TK1_SET:
        readed_status = slave.readCoilFromBuffer(i);
        readed_status = !readed_status;

        Serial.print("wpadlo tk1: ");
        Serial.println(readed_status);
        digitalWrite(PIN_TK1, readed_status);
        EEPROM.put(PIN_TK1_EE * 2, readed_status);
        break;

      case PIN_TK2_SET:
        readed_status = slave.readCoilFromBuffer(i);
        readed_status = !readed_status;

        Serial.print("wpadlo tk2: ");
        Serial.println(readed_status);
        digitalWrite(PIN_TK2, readed_status);
        EEPROM.put(PIN_TK2_EE * 2, readed_status);
        break;
      case PIN_TK3_SET:
        readed_status = slave.readCoilFromBuffer(i);
        readed_status = !readed_status;

        Serial.print("wpadlo tk3: ");
        Serial.println(readed_status);
        digitalWrite(PIN_TK3, readed_status);
        EEPROM.put(PIN_TK3_EE * 2, readed_status);
        break;
      case PIN_TK4_SET:
        readed_status = slave.readCoilFromBuffer(i);
        readed_status = !readed_status;

        Serial.print("wpadlo tk4: ");
        Serial.println(readed_status);
        digitalWrite(PIN_TK4, readed_status);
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
        Serial.print("usuniecie czujnika z pamieci: ");
        Serial.println(address + i - REMOVE_DS_1);
        memset (sensor_address_array[address + i - REMOVE_DS_1], 0xFF, sizeof(sensor_address_array[address + i - REMOVE_DS_1]));
        EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);
        break;
      case REMOVE_DS_ALL:
        Serial.print("usuniecie wszystkich czujnikow");
        memset (sensor_address_array, 0xFF, sizeof(sensor_address_array));
        EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);
        break;


      case FACTORY_RESET_DEVICE:
        Serial.print("factory_reset: ");
        for (int k = 0 ; k < EEPROM.length() ; k++) {
          EEPROM.write(i, 0);
        }
        setup();
        //asm volatile ("  jmp 0");
        //void(* resetFunc) (void) = 0;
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


  Serial.println("Write Holding Register 6");



  for (int i = 0; i < length; i++) {

    switch (address + i) {
      case ANALOG_OUTPUT1:
        value = slave.readRegisterFromBuffer(i);
         Serial.print("AO1:");
        if (value <= 1000) {
          EEPROM.put(ANALOG_OUTPUT1_EE * 2, value);
          float conv_value=(float)value/1000*255;
          Serial.println((int)conv_value);          
          analogWrite(PIN_ANALOG_OUT1, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
          Serial.println("zapis");          
        }
        break;

      case ANALOG_OUTPUT2:
        value = slave.readRegisterFromBuffer(i);
         Serial.print("AO2:");
         Serial.println(value);
        if (value <= 1000) {
          EEPROM.put(ANALOG_OUTPUT2_EE * 2, value);
          float conv_value=(float)value/1000*255;
          Serial.println(conv_value);          
          analogWrite(PIN_ANALOG_OUT2, (int)conv_value); //Generujemy sygnał o zadanym wypełnieniu
          Serial.println("zapis");

        }
        break;

      case DIGITAL_OUTPUT_PWM_1:
        Serial.println("PWM1");
        value = slave.readRegisterFromBuffer(i);
        if (value <= 1000) {

          Serial.println(value);
          EEPROM.put(DIGITAL_OUTPUT_PWM_1_EE * 2, value);
          float conv_value=(float)value/1000*255;
          SoftPWMSet(PIN_TK1, (int)conv_value);
          //		  SoftPWMSet(LED_BUILTIN, value);
        }
        break;

      case DIGITAL_OUTPUT_PWM_2:
        Serial.println("PWM2");
        value = slave.readRegisterFromBuffer(i);
        if (value <= 1000) {

          Serial.println(value);
          EEPROM.put(DIGITAL_OUTPUT_PWM_2_EE * 2, value);
          float conv_value=(float)value/1000*255;
          SoftPWMSet(PIN_TK2, (int)conv_value);
          //		  SoftPWMSet(LED_BUILTIN, value);
        }
        break;

      case DIGITAL_OUTPUT_PWM_3:
        Serial.println("PWM3");
        value = slave.readRegisterFromBuffer(i);
        if (value <= 1000) {

          Serial.println(value);
          EEPROM.put(DIGITAL_OUTPUT_PWM_3_EE * 2, value);
          float conv_value=(float)value/1000*255;
          SoftPWMSet(PIN_TK3, (int)conv_value);
          //		  SoftPWMSet(LED_BUILTIN, value);
        }
        break;

      case DIGITAL_OUTPUT_PWM_4:
        Serial.println("PWM4");
        value = slave.readRegisterFromBuffer(i);
        if (value <= 1000) {

          Serial.println(value);
          EEPROM.put(DIGITAL_OUTPUT_PWM_4_EE * 2, value);
          float conv_value=(float)value/1000*255;
          SoftPWMSet(PIN_TK4, (int)conv_value);
          //		  SoftPWMSet(LED_BUILTIN, value);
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

      case PID_IN_SOURCE_EVENT:
        PID_IN_SOURCE = slave.readRegisterFromBuffer(i);
        break;
      case PID_SETPOINT_SOURCE_EVENT:
        PID_SETPOINT_SOURCE = slave.readRegisterFromBuffer(i);
        break;
      case PID_OUT_SOURCE_EVENT:
        PID_OUT_SOURCE = slave.readRegisterFromBuffer(i);
        break;
      case PID_IN_VALUE:
        Input = slave.readRegisterFromBuffer(i) / 100;
        break;
      case PID_SETPOINT_VALUE:
        Setpoint = slave.readRegisterFromBuffer(i) / 100;
        break;
      case PID_OUT_VALUE:
        Output = slave.readRegisterFromBuffer(i) / 100;
        break;
      case PID_DERIVATIVEGAIN:
        consKd = (double)(slave.readRegisterFromBuffer(i) / 100);
        break;
      case PID_INTEGRALGAIN:
        consKi = (double)(slave.readRegisterFromBuffer(i) / 100);
        break;
      case PID_PROPORTIONALGAIN:
        consKp = (double)(slave.readRegisterFromBuffer(i) / 100);
        break;
//      case PID_INITIALVALUEOUT:
//        break;
      case SLAVE_ID_EVENT:
        value = slave.readRegisterFromBuffer(i);
        if (value < 255) {
          SLAVE_ID = value;
          slave.setUnitAddress(SLAVE_ID);
          EEPROM.put(SLAVE_ID_EE, SLAVE_ID);
          setup();
        }
        break;

      default:
        break;
    }
  }

  //  // write to eeprom.
  //  for (int i = 0; i < length; i++) {
  //    registerIndex = address + i;
  //
  //    // get uint16_t value from the request buffer.
  //    value = slave.readRegisterFromBuffer(i);
  //
  //    EEPROM.put(registerIndex * 2, value);
  //
  //    /* if this register sets digital pins mode,
  //       set the digital pins mode.
  //    */
  //    if (registerIndex > 2 && registerIndex < 14 && registerIndex != CTRL_PIN) {
  //      // use the register value to set pin mode.
  //      switch (value) {
  //        case PIN_MODE_INPUT:
  //          pinMode(registerIndex, INPUT);
  //          break;
  //        case PIN_MODE_OUTPUT:
  //          pinMode(registerIndex, OUTPUT);
  //          break;
  //      }
  //    }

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
      Serial.println("byl odczyt");
      return (word(hi, lo)); //joing bytes
    }
    else { //error
      return (0); //joing bytes

      Serial.println("blad1");
      //do something here if you like
    }
  }
  else { //error
    return (0); //joing bytes   Serial.println("blad2");
    //do something here if you like
  }
}
