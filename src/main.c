#include "args.h"
#include "clog.h"
#include "quiz.h"

int qz_priority = CLOG_PRIORITY_WARN;

int main(const int argc, char ** argv) {
  qz_quiz(qz_args_parse(argc, argv));
  return 0;
}
