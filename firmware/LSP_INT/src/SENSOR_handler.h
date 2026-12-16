#ifndef SENSOR_HANDLER_H
#define SENSOR_HANDLER_H

#include <DallasTemperature.h>
#include "definitions.h"
#include <EEPROM.h>
#include "addresses.h"


void Search_DS_all(void);

void Remove_DS_all(void);

void Refresh_DS_all(void);


#endif
