#ifndef BIGMACLOCK_ZIPCODES_H
#define BIGMACLOCK_ZIPCODES_H

#include <stddef.h>
#include <stdint.h>

#define ZIP_TEXT_SIZE 6
#define ZIP_LABEL_SIZE 64

/* Return the leading digit on success, or -1 for anything but five ASCII digits. */
int ZipPrefix(const char *zip, unsigned *suffix);

/* Rows are sorted, eight bytes each: BE16 ZIP suffix, BE24 lat and BE24 lon. */
int ZipFind(const unsigned char *rows, size_t bytes, unsigned suffix,
            int32_t *lat, int32_t *lon, size_t *index);
int ZipReadLabel(const unsigned char *labels, size_t bytes, size_t count,
                 size_t index, char out[ZIP_LABEL_SIZE]);

#endif
