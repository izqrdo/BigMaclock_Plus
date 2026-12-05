#include "weather.h"
#include <Events.h>
#include <OpenTptInternet.h>
#include <Resources.h>
#include <stdio.h>
#include <string.h>

#define TICKS(seconds) ((unsigned long)(seconds) * 60)

static enum { Idle, Connecting, Sending, Receiving } state;
static int otStarted;
static EndpointRef tcp;
static DNSAddress address;
static unsigned long started, lastAttempt, delay, lastGood;
static int live, haveGood, locationValid;
static char activeZIP[ZIP_TEXT_SIZE];
static char text[12] = "--";
static char lat[WEATHER_COORD_SIZE], lon[WEATHER_COORD_SIZE];
static char request[256], response[4096];
static size_t sent, received, requestSize;


static void CloseConnection(void) {
  if (tcp) {
    OTCloseProvider(tcp);
    tcp = NULL;
  }
}

static int Finish(unsigned long now, int complete) {
  int changed = 0, f;
  CloseConnection();
  state = Idle;
  lastAttempt = now;
  delay = TICKS(60);
  if (complete && !memchr(response, '\0', received)) {
    response[received] = '\0';
    if (WeatherParseResponse(response, &f)) {
      char next[sizeof(text)];
      snprintf(next, sizeof(next), "%d\xA1" "F", f);
      changed = strcmp(text, next) != 0;
      strcpy(text, next);
      haveGood = 1;
      lastGood = now;
      delay = TICKS(15 * 60);
    }
  }
  return changed;
}

static int StartRequest(unsigned long now) {
  OSStatus err;
  TCall call;
  started = now;
  if (!otStarted) {
    if (InitOpenTransport() != noErr) return Finish(now, 0);
    otStarted = 1;
  }
  int n = snprintf(request, sizeof(request),
      "GET /v1/forecast?latitude=%s&longitude=%s&current=temperature_2m"
      "&temperature_unit=fahrenheit&forecast_days=1 HTTP/1.0\r\n"
      "Host: " WEATHER_HOST "\r\nConnection: close\r\n\r\n", lat, lon);
  if (n <= 0 || (size_t)n >= sizeof(request)) return Finish(now, 0);
  requestSize = (size_t)n;
  sent = received = 0;
  tcp = OTOpenEndpoint(OTCreateConfiguration(kTCPName), 0, NULL, &err);
  if (!tcp || OTBind(tcp, NULL, NULL) != noErr || OTSetNonBlocking(tcp) != noErr)
    return Finish(now, 0);
  memset(&call, 0, sizeof(call));
  /* AF_DNS lets Open Transport resolve the host as part of the connect. */
  call.addr.buf = (unsigned char *)&address;
  call.addr.len = call.addr.maxlen = OTInitDNSAddress(&address, WEATHER_HOST ":80");
  err = OTConnect(tcp, &call, NULL);
  if (err == noErr) state = Sending;
  else if (err == kOTNoDataErr) state = Connecting;
  else return Finish(now, 0);
  return 0;
}

static void FormatCoordinate(int32_t position, char *out) {
  long magnitude = position < 0 ? -(long)position : (long)position;
  snprintf(out, WEATHER_COORD_SIZE, "%s%ld.%04ld", position < 0 ? "-" : "",
           magnitude / 10000, magnitude % 10000);
}

static int LookupZIP(const char *zip, int32_t *a, int32_t *b, char *label) {
  unsigned suffix;
  size_t index;
  int prefix = ZipPrefix(zip, &suffix);
  if (prefix < 0) return WeatherBadZIP;
  Handle block = Get1Resource('ZIPC', 128 + prefix);
  if (!block) return WeatherUnknownZIP;
  long size = GetHandleSize(block);
  int found = size > 0 && *block &&
      ZipFind((const unsigned char *)*block, (size_t)size, suffix, a, b, &index);
  ReleaseResource(block);
  if (found && label) {
    block = Get1Resource('ZLBL', 128 + prefix);
    if (!block) return WeatherUnknownZIP;
    long length = GetHandleSize(block);
    found = length > 0 && *block && ZipReadLabel((const unsigned char *)*block,
        (size_t)length, (size_t)size / 8, index, label);
    ReleaseResource(block);
  }
  return found ? WeatherAcceptedZIP : WeatherUnknownZIP;
}

int WeatherZIPLabel(const char *zip, char label[ZIP_LABEL_SIZE]) {
  int32_t a, b;
  return LookupZIP(zip, &a, &b, label);
}

int WeatherSetZIP(const char *zip) {
  int32_t a, b;
  int status = LookupZIP(zip, &a, &b, NULL);
  if (status != WeatherAcceptedZIP) return status;
  if (!locationValid || strcmp(activeZIP, zip)) {
    CloseConnection();
    strcpy(activeZIP, zip);
    FormatCoordinate(a, lat);
    FormatCoordinate(b, lon);
    strcpy(text, "--");
    haveGood = 0;
    locationValid = 1;
    state = Idle;
    delay = 0;
  }
  return WeatherAcceptedZIP;
}

void WeatherEnable(int enabled) {
  if (!enabled && live) WeatherStop();
  live = enabled != 0;
}

const char *WeatherText(void) { return live ? text : "20.5\xA1" "C"; }

int WeatherPoll(void) {
  if (!live || !locationValid) return 0;
  unsigned long now = TickCount();
  int changed = 0;
  OTResult result;
  if (haveGood && now - lastGood >= TICKS(60 * 60)) {
    strcpy(text, "--");
    haveGood = 0;
    changed = 1;
  }
  if (state != Idle && now - started >= TICKS(12))
    return Finish(now, 0) || changed;
  switch (state) {
  case Idle:
    if (now - lastAttempt >= delay) return StartRequest(now) || changed;
    break;
  case Connecting:
    result = OTRcvConnect(tcp, NULL);
    if (result == noErr) state = Sending;
    else if (result != kOTNoDataErr) return Finish(now, 0) || changed;
    break;
  case Sending:
    result = OTSnd(tcp, request + sent, requestSize - sent, 0);
    if (result > 0) {
      sent += result;
      if (sent == requestSize) state = Receiving;
    } else if (result != 0 && result != kOTFlowErr && result != kOTNoDataErr) {
      return Finish(now, 0) || changed;
    }
    break;
  case Receiving: {
    OTFlags flags = 0;
    size_t room = sizeof(response) - received - 1;
    if (!room) return Finish(now, 0) || changed;
    result = OTRcv(tcp, response + received, room, &flags);
    if (result > 0) received += result;
    else if (result == kOTLookErr) {
      OTResult event = OTLook(tcp);
      if (event == T_ORDREL) {
        if (OTRcvOrderlyDisconnect(tcp) != noErr) return Finish(now, 0) || changed;
        OTSndOrderlyDisconnect(tcp);
        return Finish(now, 1) || changed;
      }
      if (event != T_GODATA) return Finish(now, 0) || changed;
    } else if (result != 0 && result != kOTNoDataErr) {
      return Finish(now, 0) || changed;
    }
    break;
  }
  }
  return changed;
}

void WeatherStop(void) {
  CloseConnection();
  if (otStarted) CloseOpenTransport();
  live = otStarted = locationValid = haveGood = 0;
  state = Idle;
  delay = 0;
  strcpy(text, "--");
}
