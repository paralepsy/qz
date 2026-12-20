#include "quiz.h"

#include <curl/curl.h>
#include <curl/easy.h>
#include <curl/urlapi.h>

#include "args.h"
#include "yyjson.h"

yyjson_doc * qz_json(qz_args args);

void qz_quiz(qz_args args) {
  yyjson_doc * doc = qz_json(args);
  // qz_exec(doc);
  yyjson_doc_free(doc);
}
