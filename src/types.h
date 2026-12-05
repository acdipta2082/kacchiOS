/* types.h - Fixed-width integer types and NULL
 *
 * kacchiOS is built with -nostdinc, so the standard headers are not
 * available. These definitions assume the 32-bit i686 target.
 */
#ifndef TYPES_H
#define TYPES_H

typedef unsigned int   uint32_t;
typedef unsigned short uint16_t;
typedef unsigned char  uint8_t;
typedef int            int32_t;
typedef short          int16_t;
typedef char           int8_t;

typedef uint32_t size_t;

#define NULL  ((void*)0)

#endif
