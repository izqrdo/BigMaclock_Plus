#include "zipcodes.h"
#include <string.h>

int ZipPrefix(const char *zip, unsigned *suffix) {
  unsigned value = 0;
  for (unsigned i = 0; i < ZIP_TEXT_SIZE - 1; ++i) {
    if (zip[i] < '0' || zip[i] > '9') return -1;
    value = value * 10 + (unsigned)(zip[i] - '0');
  }
  if (zip[ZIP_TEXT_SIZE - 1] != '\0') return -1;
  *suffix = value % 10000;
  return (int)(value / 10000);
}

static int32_t Signed24(const unsigned char *p) {
  int32_t value = ((int32_t)p[0] << 16) | ((int32_t)p[1] << 8) | p[2];
  return value < 0x800000 ? value : value - 0x1000000;
}

int ZipFind(const unsigned char *rows, size_t bytes, unsigned suffix,
            int32_t *lat, int32_t *lon, size_t *index) {
  if (bytes % 8 != 0 || suffix >= 10000) return 0;
  size_t left = 0, right = bytes / 8;
  while (left < right) {
    size_t mid = left + (right - left) / 2;
    const unsigned char *row = rows + mid * 8;
    unsigned key = ((unsigned)row[0] << 8) | row[1];
    if (key < suffix) {
      left = mid + 1;
    } else if (key > suffix) {
      right = mid;
    } else {
      int32_t a = Signed24(row + 2), b = Signed24(row + 5);
      if (a < -900000 || a > 900000 || b < -1800000 || b > 1800000) return 0;
      *lat = a;
      *lon = b;
      *index = mid;
      return 1;
    }
  }
  return 0;
}

int ZipReadLabel(const unsigned char *labels, size_t bytes, size_t count,
                 size_t index, char out[ZIP_LABEL_SIZE]) {
  if (index >= count || count > bytes / 2) return 0;
  size_t offset = ((unsigned)labels[index * 2] << 8) | labels[index * 2 + 1];
  size_t start = count * 2;
  if (offset >= bytes - start) return 0;
  const unsigned char *label = labels + start + offset;
  size_t remaining = bytes - start - offset;
  if (remaining > ZIP_LABEL_SIZE) remaining = ZIP_LABEL_SIZE;
  const unsigned char *end = memchr(label, 0, remaining);
  if (!end || end == label) return 0;
  memcpy(out, label, (size_t)(end - label) + 1);
  return 1;
}
