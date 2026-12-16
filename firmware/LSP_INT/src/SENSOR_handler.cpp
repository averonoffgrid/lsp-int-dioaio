#include "SENSOR_handler.h"

OneWire oneWire(12); //Podłączenie do A5
DallasTemperature sensors(&oneWire); //Przekazania informacji do biblioteki

DeviceAddress tempDeviceAddress;
DeviceAddress sensor_address_array[16];

volatile unsigned long ds_read_timer = 0;

void Refresh_DS_all(void){
	Remove_DS_all();
	Search_DS_all();
}


void Remove_DS_all(void){
	memset (sensor_address_array, 0xFF, sizeof(sensor_address_array));
	EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);  
}

void Search_DS_all(void){
	// memset (sensor_address_array, 0xFF, sizeof(sensor_address_array));
	// EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);
	
	EEPROM.get(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);

	for (uint8_t i = 0; i < sensors.getDeviceCount(); i++) {

    uint8_t whole_FF = 0;
    uint8_t first_free = 0xFF;
    bool ds_added = 1;
    
    sensors.getAddress(tempDeviceAddress, i);
    for (uint8_t k = 0; k <= 15; k++) { //szukanie wolnego miejsca i czy ten czujnij nie byl juz dodawany w tablicy adresow
		ds_added = 1; //ds nie dodany

		for (uint8_t j = 0; j <= 7; j++) {
			if ( (tempDeviceAddress[j] != sensor_address_array[k][j]) ) {
				ds_added = 0; //ds nie dodany
			}
			if (sensor_address_array[k][j] == 0xFF) {
				whole_FF++;
			}
		}
		if (whole_FF == 8 && first_free == 0xFF) { //wolna przestrzen w tablicy
			first_free = k;
		}
		whole_FF = 0;
		
		if (ds_added == 1) { //czujnik byl juz dodany
			break;
		}
	
	
    }
    if (ds_added == 0 && first_free != 0xFF) {
		memcpy(sensor_address_array[first_free], tempDeviceAddress, sizeof tempDeviceAddress);
		first_free = 0xFF;
    }

    //	  sensor_address_array[i]=tempDeviceAddress;
    //for (int k=0; k<=7; k++){
    //}
  }

	EEPROM.put(SENSOR_ADDRESS_ARRAY_EE, sensor_address_array);
}