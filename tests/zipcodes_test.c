#include "zipcodes.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
  unsigned suffix;
  assert(ZipPrefix("00901", &suffix) == 0 && suffix == 901);
  assert(ZipPrefix("72641", &suffix) == 7 && suffix == 2641);
  assert(ZipPrefix("", &suffix) == -1);
  assert(ZipPrefix("901", &suffix) == -1);
  assert(ZipPrefix("00901-0001", &suffix) == -1);
  assert(ZipPrefix("009O1", &suffix) == -1);
  assert(ZipPrefix(" 0901", &suffix) == -1);
  assert(argc == 2);

  size_t total = 0;
  for (int prefix = 0; prefix < 10; ++prefix) {
    unsigned char data[80000], labels[80000];
    char path[256];
    assert(snprintf(path, sizeof(path), "%s/zip%d.bin", argv[1], prefix) > 0);
    FILE *f = fopen(path, "rb");
    assert(f);
    size_t size = fread(data, 1, sizeof(data), f);
    assert(feof(f) && !ferror(f) && size && size % 8 == 0);
    fclose(f);
    assert(snprintf(path, sizeof(path), "%s/label%d.bin", argv[1], prefix) > 0);
    f = fopen(path, "rb");
    assert(f);
    size_t labelSize = fread(labels, 1, sizeof(labels), f);
    assert(feof(f) && !ferror(f) && labelSize);
    fclose(f);
    size_t offset = 0;
    for (unsigned code = 0; code < 10000; ++code) {
      int expected = offset < size && ((((unsigned)data[offset] << 8) | data[offset + 1]) == code);
      int32_t lat, lon;
      size_t index;
      assert(ZipFind(data, size, code, &lat, &lon, &index) == expected);
      if (expected) {
        char label[ZIP_LABEL_SIZE];
        assert(index == offset / 8);
        assert(ZipReadLabel(labels, labelSize, size / 8, index, label));
        ++total;
        offset += 8;
        if (prefix == 0 && code == 901)
          assert(lat == 184663 && lon == -661057 && !strcmp(label, "San Juan, PR"));
        if (prefix == 7 && code == 2641)
          assert(lat == 360038 && lon == -932048 && !strcmp(label, "Jasper, AR"));
        if (prefix == 0 && code == 9001) assert(!strcmp(label, "APO AA"));
      }
    }
    assert(offset == size);
    int32_t lat, lon;
    size_t index;
    char label[ZIP_LABEL_SIZE];
    assert(!ZipFind(data, size - 1, 901, &lat, &lon, &index));
    assert(!ZipFind(data, size, 10000, &lat, &lon, &index));
    assert(!ZipReadLabel(labels, 2, size / 8, 0, label));
    assert(!ZipReadLabel(labels, labelSize, size / 8, size / 8, label));
    if (prefix == 0) assert(ZipFind(data, size, 901, &lat, &lon, &index));
    if (prefix == 7) assert(ZipFind(data, size, 2641, &lat, &lon, &index));
  }
  assert(total >= 40000);
  printf("All 100000 inputs checked against %zu sorted ZIP records and place labels\n", total);
  return 0;
}
