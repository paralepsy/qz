#include "args.h"
#include "util.h"
#include "yyjson.h"

void qz_exec(qz_args args, yyjson_doc * doc) {
  yyjson_val * root = yyjson_doc_get_root(doc);

#ifndef QZ_OFFLINE
  if (!args.file) {
    yyjson_val * response_code = yyjson_obj_get(root, "response_code");

    if (!response_code)
      qz_fatal("malformed opentdb response: no 'response_body' key");
    if (!yyjson_is_int(response_code))
      qz_fatal("malformed opentdb response: 'response_body' must be an int");

    int respcode = 0;
    if ((respcode = yyjson_get_int(response_code)))
      qz_fatal("opentdb request failed: response_code %d", respcode);
  }
#endif

  yyjson_val * results = yyjson_obj_get(root, "results");
  if (!results)
    qz_fatal("malformed opentdb response: no 'results' key");
  if (!yyjson_is_arr(results))
    qz_fatal("malformed opentdb response: 'results' must be an array");

  yyjson_val * result = NULL;
  size_t idx = 0, max = 0;

  yyjson_arr_foreach(results, idx, max, result) {
    if (!yyjson_is_obj(result))
      qz_fatal("malformed opentdb response: every item in 'results' must be an "
               "object");

    qz_type qtype = args.type;
    if (args.type) {
      yyjson_val * type = yyjson_obj_get(result, "type");
      if (!qtype)
        qz_fatal("malformed opentdb response: every object in 'results' must "
                 "have a 'type' field");
      if (!yyjson_is_str())
    }
  }
}
