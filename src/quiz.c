#include "quiz.h"

#include "args.h"
#include "yyjson.h"

yyjson_doc * qz_json(qz_args args);
void qz_exec(qz_args args, yyjson_doc * doc);

void qz_quiz(qz_args args) {
  yyjson_doc * doc = qz_json(args);
  qz_exec(args, doc);
  yyjson_doc_free(doc);
}
