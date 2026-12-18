#ifndef QZ_ARGS_H
#define QZ_ARGS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum qz_type {
  QZ_TYPE_BOTH,
  QZ_TYPE_BOOLEAN,
  QZ_TYPE_MULTIPLE,
} qz_type;

typedef struct qz_args {
  const char * file;     // custom quizfile instead of OpenTDB
  uintmax_t amount;      // amount of questions to ask for
  const char * category; // translate this into OpenTDB category IDs?
  qz_type type;
  const char * difficulty;
} qz_args;

qz_args qz_args_parse(const int argc, const char * const * argv);

#endif
