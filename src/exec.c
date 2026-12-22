#include <curl/curl.h>
#include <time.h>

#include "args.h"
#include "util.h"
#include "yyjson.h"

void qz_exec(qz_args args, yyjson_doc * doc) {
  srand(time(NULL));
  yyjson_val * root = yyjson_doc_get_root(doc);

  yyjson_val * results = yyjson_obj_get(root, "results");
  if (!results || !yyjson_is_arr(results))
    return;

  yyjson_val * result = NULL;
  size_t idx = 0, max = 0;
  char uabuf[256] = {0};

  yyjson_arr_foreach(results, idx, max, result) {
    if (!yyjson_is_obj(result))
      qz_error("every item in 'results' must be an object");

    if (args.type && args.file) {
      yyjson_val * type = yyjson_obj_get(result, "type");

      if (!type || !yyjson_is_str(type) ||
          (!strcmp(yyjson_get_str(type), "boolean") &&
           args.type != QZ_TYPE_BOOLEAN) ||
          (!strcmp(yyjson_get_str(type), "multiple") &&
           args.type != QZ_TYPE_MULTIPLE))
        continue;
    }

    yyjson_val * question = yyjson_obj_get(result, "question");
    if (!question || !yyjson_is_str(question))
      continue;

    yyjson_val * correct_answer = yyjson_obj_get(result, "correct_answer");
    if (!correct_answer || !yyjson_is_str(correct_answer))
      continue;

    yyjson_val * incorrect_answers =
        yyjson_obj_get(result, "incorrect_answers");
    if (!incorrect_answers || !yyjson_is_arr(incorrect_answers))
      continue;

    int outlength = 0;
    char * cabuf =
        curl_easy_unescape(NULL, yyjson_get_str(correct_answer), 0, &outlength);

    yyjson_val * incorrect_answer = NULL;
    size_t idx2 = 0, max2 = 0;

    bool done = false;
    yyjson_arr_foreach(incorrect_answers, idx2, max2, incorrect_answer) {
      if (!yyjson_is_str(incorrect_answer))
        continue;
      if (!done && rand() % 2) {
        done = true;
        printf("%.*s\n", outlength, cabuf);
      }
      int ol = 0;
      char * unescape =
          curl_easy_unescape(NULL, yyjson_get_str(incorrect_answer), 0, &ol);
      printf("%.*s\n", ol, unescape);
      curl_free(unescape);
    }

    if (!done)
      printf("%.*s\n", outlength, cabuf);

    int ol = 0;
    char * q = curl_easy_unescape(NULL, yyjson_get_str(question), 0, &ol);

    printf("%.*s\nANSWER: ", ol, q);
    fflush(stdout); // don't forget to flush
    fgets(uabuf, sizeof(uabuf), stdin);

    uabuf[strcspn(uabuf, "\n")] = '\0';
    qz_tolower(uabuf);
    qz_tolower(cabuf);

    if (!strcasecmp(cabuf, uabuf))
      puts("CORRECT\n");
    else
      puts("INCORRECT\n");

    curl_free(q);
    curl_free(cabuf);
  }
}
