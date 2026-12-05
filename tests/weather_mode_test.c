#include "classic_mac_stubs.h"
#include "weather.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned long ticks;
static unsigned opens, closes, endpoints, disconnected, sent;
static int pending, stall;
static int endpoint, config;

unsigned long TickCount(void) { return ticks; }
static char zip[] = "\x03\x85\x02\xd1\x57\xf5\xe9\xbf";
static char zipLabel[] = "\0\0San Juan, PR";
static char *zipPtr = zip, *labelPtr = zipLabel;
Handle Get1Resource(unsigned kind, short id) {
  if (id != 128) return NULL;
  if (kind == 'ZIPC') return &zipPtr;
  if (kind == 'ZLBL') return &labelPtr;
  return NULL;
}
long GetHandleSize(Handle h) {
  assert(h == &zipPtr || h == &labelPtr);
  return h == &zipPtr ? sizeof(zip) - 1 : sizeof(zipLabel);
}
void ReleaseResource(Handle h) { assert(h == &zipPtr || h == &labelPtr); }

OSStatus InitOpenTransport(void) { ++opens; return noErr; }
void CloseOpenTransport(void) { assert(opens == closes + 1); ++closes; }
OSStatus OTCloseProvider(EndpointRef ep) {
  assert(ep == &endpoint && endpoints == disconnected + 1);
  ++disconnected; return noErr;
}
void *OTCreateConfiguration(const char *name) { assert(!strcmp(name, "tcp")); return &config; }
EndpointRef OTOpenEndpoint(void *c, unsigned flags, void *info, OSStatus *err) {
  assert(c == &config && !flags && !info && endpoints == disconnected);
  ++endpoints; *err = noErr; return &endpoint;
}
OSStatus OTBind(EndpointRef ep, void *snd, void *rcv) {
  assert(ep == &endpoint && !snd && !rcv); return noErr;
}
OSStatus OTSetNonBlocking(EndpointRef ep) { assert(ep == &endpoint); return noErr; }
size_t OTInitDNSAddress(DNSAddress *addr, const char *text) {
  assert(!strcmp(text, WEATHER_HOST ":80")); strcpy(addr->name, text); return strlen(text) + 1;
}
OSStatus OTConnect(EndpointRef ep, TCall *snd, TCall *rcv) {
  assert(ep == &endpoint && snd->addr.len && !rcv); return kOTNoDataErr;
}
OSStatus OTRcvConnect(EndpointRef ep, TCall *call) {
  assert(ep == &endpoint && !call); return stall ? kOTNoDataErr : noErr;
}
OTResult OTSnd(EndpointRef ep, const void *buf, size_t count, OTFlags flags) {
  assert(ep == &endpoint && count && !flags);
  assert(strstr(buf, "latitude=18.4663&longitude=-66.1057"));
  ++sent; pending = 1; return (OTResult)count;
}
OTResult OTRcv(EndpointRef ep, void *buf, size_t count, OTFlags *flags) {
  static const char fixture[] = "HTTP/1.0 200 OK\r\n\r\n"
      "{\"current_units\":{\"temperature_2m\":\"\\u00b0F\"},\"current\":{\"temperature_2m\":72.4}}";
  assert(ep == &endpoint && count > sizeof(fixture) && flags);
  if (!pending) return kOTLookErr;
  pending = 0;
  memcpy(buf, fixture, sizeof(fixture) - 1);
  return sizeof(fixture) - 1;
}
OTResult OTLook(EndpointRef ep) { assert(ep == &endpoint); return T_ORDREL; }
OSStatus OTRcvOrderlyDisconnect(EndpointRef ep) { assert(ep == &endpoint); return noErr; }
OSStatus OTSndOrderlyDisconnect(EndpointRef ep) { assert(ep == &endpoint); return noErr; }

static void SetLive(void) {
  assert(WeatherSetZIP("00901") == WeatherAcceptedZIP);
  WeatherEnable(1);
  assert(!strcmp(WeatherText(), "--"));
}

int main(void) {
  const char *fixed = "20.5\xA1" "C";
  assert(!strcmp(WeatherText(), fixed));
  char label[ZIP_LABEL_SIZE];
  assert(WeatherZIPLabel("", label) == WeatherBadZIP);
  assert(WeatherZIPLabel("009", label) == WeatherBadZIP);
  assert(WeatherZIPLabel("00X01", label) == WeatherBadZIP);
  assert(WeatherZIPLabel("99999", label) == WeatherUnknownZIP);
  assert(WeatherZIPLabel("00901", label) == WeatherAcceptedZIP);
  assert(!strcmp(label, "San Juan, PR"));
  assert(WeatherSetZIP("") == WeatherBadZIP);
  assert(WeatherSetZIP("99999") == WeatherUnknownZIP);
  WeatherEnable(1);  // Migrated preference with no valid ZIP.
  assert(!strcmp(WeatherText(), "--"));
  for (unsigned i = 0; i < 20; ++i) {
    ticks += 60 * 60;
    assert(!WeatherPoll());
  }
  assert(!opens && !endpoints && !sent);

  WeatherEnable(0);
  assert(!strcmp(WeatherText(), fixed));

  SetLive();
  assert(!opens);              // Enabling configures, the next poll starts the request.
  for (unsigned i = 0; i < 4; ++i) assert(!WeatherPoll());
  assert(WeatherPoll());
  assert(!strcmp(WeatherText(), "72\xA1" "F"));
  assert(opens == 1 && endpoints == 1 && sent == 1 && disconnected == 1);

  stall = 1;
  ticks += 15 * 60 * 60;
  assert(!WeatherPoll());       // New request stuck connecting.
  assert(endpoints == 2 && disconnected == 1);
  WeatherEnable(0);
  assert(!strcmp(WeatherText(), fixed) && disconnected == 2 && closes == 1);
  ticks += 60 * 60 * 60;
  assert(!WeatherPoll() && endpoints == 2 && opens == 1 && sent == 1);

  SetLive();
  assert(!WeatherPoll());       // Re-enabling tries immediately and doesn't reuse old weather.
  ticks += 12 * 60;
  assert(!WeatherPoll() && !strcmp(WeatherText(), "--"));
  assert(endpoints == 3 && disconnected == 3 && opens == 2 && sent == 1);
  WeatherEnable(0);
  assert(!strcmp(WeatherText(), fixed) && closes == 2);
  WeatherStop();
  assert(closes == 2);
  puts("Weather mode tests passed: zero calls while off, cancellation, re-enable, timeout");
  return 0;
}
