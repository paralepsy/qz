#ifndef QZ_UTIL_H
#define QZ_UTIL_H

// IWYU pragma: begin_exports
#include <stdlib.h>

#include "clog.h"
// IWYU pragma: end_exports

#define qz_fatal(format) (clog(clog_error, format), exit(EXIT_FAILURE))

#define qz_fatalf(format, ...)                                                 \
  (clog(clog_error, format, __VA_ARGS__), exit(EXIT_FAILURE))

#endif
