#ifndef QZ_ARGS_H
#define QZ_ARGS_H

#include <stdbool.h>

typedef enum qz_type {
  QZ_TYPE_BOTH,
  QZ_TYPE_BOOLEAN,
  QZ_TYPE_MULTIPLE,
} qz_type;

typedef struct qz_args {
  const char * file;     // custom quizfile instead of OpenTDB
  unsigned int amount;   // amount of questions to ask for
  const char * category; // translate this into OpenTDB category IDs?
  qz_type type;
  char * difficulty;
} qz_args;

qz_args qz_args_parse(const int argc, char ** argv);

#endif
