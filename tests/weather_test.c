#include "weather.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define OK "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n"
#define UNITS "\"current_units\":{\"temperature_2m\":\"\\u00b0F\"}"

int main(int argc, char **argv) {
  int f = 0;
  if (argc == 2) {
    char wire[4096];
    FILE *in = fopen(argv[1], "rb");
    assert(in);
    size_t n = fread(wire, 1, sizeof(wire) - 1, in);
    assert(feof(in) && !ferror(in));
    fclose(in);
    wire[n] = 0;
    assert(WeatherParseResponse(wire, &f));
    printf("Real HTTP response parsed as %d F\n", f);
    return 0;
  }

  assert(WeatherParseResponse(OK "{" UNITS ",\"current\":{\"time\":\"foo\",\"temperature_2m\":82.75}}", &f) && f == 83);
  assert(WeatherParseResponse(OK "{\"current\":{\"temperature_2m\":-12.5}," UNITS "}", &f) && f == -13);
  assert(WeatherParseResponse(OK "{\"current\":{\"temperature_2m\":0}," UNITS "}", &f) && f == 0);
  assert(!WeatherParseResponse("HTTP/1.1 301 Moved\r\n\r\n{}", &f));
  assert(!WeatherParseResponse(OK "{" UNITS ",\"current\":{\"temperature_2m\":null}}", &f));
  assert(!WeatherParseResponse(OK "{" UNITS ",\"current\":{\"temperature_2m\":1e99}}", &f));
  assert(!WeatherParseResponse(OK "{" UNITS ",\"current\":{\"temperature_2m\":82.75}", &f));
  assert(!WeatherParseResponse(OK "{" UNITS ",\"current\":{\"nested\":{\"temperature_2m\":123}}}", &f));
  assert(!WeatherParseResponse(OK "{" UNITS ",\"other\":{\"current\":{\"temperature_2m\":123}}}", &f));
  assert(!WeatherParseResponse(OK "{\"current_units\":{\"temperature_2m\":\"\\u00b0C\"},\"current\":{\"temperature_2m\":23}}", &f));
  puts("Weather parser tests passed");
  return 0;
}
