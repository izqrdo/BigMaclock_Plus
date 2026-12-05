#ifndef BIGMACLOCK_WEATHER_H
#define BIGMACLOCK_WEATHER_H

#include "zipcodes.h"

#define WEATHER_COORD_SIZE 24
#define WEATHER_HOST "api.open-meteo.com"

int WeatherParseResponse(const char *response, int *fahrenheit);

enum { WeatherBadZIP = -1, WeatherUnknownZIP = 0, WeatherAcceptedZIP = 1 };
int WeatherSetZIP(const char *zip);
int WeatherZIPLabel(const char *zip, char label[ZIP_LABEL_SIZE]);
void WeatherEnable(int enabled);
int WeatherPoll(void); /* True when the display text changed. */
const char *WeatherText(void);
void WeatherStop(void);

#endif
