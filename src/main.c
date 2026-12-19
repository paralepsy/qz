#include "args.h"
#include "quiz.h"

int main(const int argc, char ** argv) {
  qz_quiz(qz_args_parse(argc, argv));
  return 0;
}
