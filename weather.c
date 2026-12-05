#include "weather.h"
#include <stdlib.h>
#include <string.h>

static int Digit(char c) { return c >= '0' && c <= '9'; }

static const char *Space(const char *p) {
  while (*p == ' ' || *p == '\r' || *p == '\n' || *p == '\t')
    ++p;
  return p;
}

static const char *Number(const char *p) {
  if (*p == '-') ++p;
  if (!Digit(*p)) return NULL;
  if (*p == '0') ++p;
  else while (Digit(*p)) ++p;
  if (*p == '.') {
    if (!Digit(*++p)) return NULL;
    while (Digit(*p)) ++p;
  }
  if (*p == 'e' || *p == 'E') {
    ++p;
    if (*p == '-' || *p == '+') ++p;
    if (!Digit(*p)) return NULL;
    while (Digit(*p)) ++p;
  }
  return p;
}


static const char *StringEnd(const char *p) {
  if (*p++ != '"') return NULL;
  while (*p != '"') {
    if ((unsigned char)*p < 32) return NULL;
    if (*p++ == '\\') {
      if (!*p || !strchr("\"\\/bfnrtu", *p)) return NULL;
      if (*p++ == 'u') {
        for (int i = 0; i < 4; ++i, ++p)
          if (!*p || !strchr("0123456789abcdefABCDEF", *p)) return NULL;
      }
    }
  }
  return p + 1;
}

static const char *ValueEnd(const char *p, unsigned depth) {
  if (depth == 8) return NULL;
  p = Space(p);
  if (*p == '"') return StringEnd(p);
  if (*p == '-' || Digit(*p)) return Number(p);
  if (!strncmp(p, "null", 4) || !strncmp(p, "true", 4)) return p + 4;
  if (!strncmp(p, "false", 5)) return p + 5;
  if (*p != '{' && *p != '[') return NULL;
  char close = (*p == '{') ? '}' : ']';
  p = Space(p + 1);
  if (*p == close) return p + 1;
  for (;;) {
    if (close == '}') {
      p = StringEnd(p);
      if (!p || *Space(p) != ':') return NULL;
      p = Space(p) + 1;
    }
    p = ValueEnd(p, depth + 1);
    if (!p) return NULL;
    p = Space(p);
    if (*p == close) return p + 1;
    if (*p != ',') return NULL;
    p = Space(p + 1);
  }
}

/* Called on an object already validated by ValueEnd. */
static const char *Field(const char *p, const char *key) {
  if (!p || *p != '{') return NULL;
  size_t n = strlen(key);
  p = Space(p + 1);
  while (*p != '}') {
    const char *end = StringEnd(p);
    const char *value = Space(Space(end) + 1);
    if ((size_t)(end - p) == n + 2 && !memcmp(p + 1, key, n)) return value;
    p = Space(ValueEnd(value, 1));
    if (*p == ',') p = Space(p + 1);
  }
  return NULL;
}

int WeatherParseResponse(const char *response, int *fahrenheit) {
  if ((strncmp(response, "HTTP/1.0 200", 12) &&
       strncmp(response, "HTTP/1.1 200", 12)) ||
      (response[12] != ' ' && response[12] != '\r')) return 0;
  const char *headersEnd = strstr(response, "\r\n\r\n");
  if (!headersEnd) return 0;
  const char *body = Space(headersEnd + 4), *end = ValueEnd(body, 0);
  if (!end || *Space(end)) return 0;
  const char *units = Field(Field(body, "current_units"), "temperature_2m");
  if (!units || (strncmp(units, "\"\xC2\xB0" "F\"", 5) &&
                 strncmp(units, "\"\\u00b0F\"", 9) &&
                 strncmp(units, "\"\\u00B0F\"", 9))) return 0;
  const char *value = Field(Field(body, "current"), "temperature_2m");
  if (!value || !Number(value)) return 0;
  double f = strtod(value, NULL);
  if (!(f >= -130 && f <= 140)) return 0;
  *fahrenheit = (int)(f < 0 ? f - 0.5 : f + 0.5);
  return 1;
}
