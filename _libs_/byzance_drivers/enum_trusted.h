#ifndef ENUM_TRUSTED_H
#define ENUM_TRUSTED_H

typedef enum {
  TRUSTED_NONE,
  TRUSTED_CONNECTED,
  TRUSTED_VERIFIED,
  _TRUSTED_LAST = TRUSTED_VERIFIED// special field for determining which is the last value of enum
} Trusted_t;

#endif /* ENUM_TRUSTED_H */
