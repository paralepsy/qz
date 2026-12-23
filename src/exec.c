#include <curl/curl.h>
#include <stdlib.h>
#include <time.h>

#include "args.h"
#include "util.h"
#include "yyjson.h"

#define QZ_ESCAPE(code) (getenv("NO_COLOR") ? "" : ("\x1b[" code "m"))
#define QZ_CYAN QZ_ESCAPE("36")
#define QZ_GRAY QZ_ESCAPE("90")
#define QZ_GREEN QZ_ESCAPE("32")
#define QZ_RESET QZ_ESCAPE("0")
#define QZ_RED QZ_ESCAPE("31")
#define QZ_IRED QZ_ESCAPE("3;31")
#define QZ_IGRAY QZ_ESCAPE("3;90")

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

    char * cabuf =
        curl_easy_unescape(NULL, yyjson_get_str(correct_answer), 0, NULL);

    size_t idx2 = 0, max2 = 0,
           target = rand() % (yyjson_arr_size(incorrect_answers) + 1);
    yyjson_val * incorrect_answer = NULL;

    char * q = curl_easy_unescape(NULL, yyjson_get_str(question), 0, NULL);

    yyjson_val * category = yyjson_obj_get(result, "category");
    const char * cat = NULL;
    if (category && yyjson_is_str(category))
      cat = curl_easy_unescape(NULL, yyjson_get_str(category), 0, NULL);

    yyjson_val * difficulty = yyjson_obj_get(result, "difficulty");
    const char * dif = NULL;
    if (difficulty && yyjson_is_str(difficulty))
      dif = curl_easy_unescape(NULL, yyjson_get_str(difficulty), 0, NULL);

    printf("%s%s %s[%s%s%s%s] [%s]%s\n", QZ_CYAN, q, QZ_GRAY, QZ_IGRAY,
           cat ? cat : "?", QZ_RESET, QZ_GRAY, dif ? dif : "?", QZ_RESET);

    yyjson_arr_foreach(incorrect_answers, idx2, max2, incorrect_answer) {
      if (idx2 == target)
        printf("%s- %s%s\n", QZ_GRAY, QZ_RESET, cabuf);
      if (!yyjson_is_str(incorrect_answer))
        continue;
      char * unescape =
          curl_easy_unescape(NULL, yyjson_get_str(incorrect_answer), 0, NULL);
      printf("%s- %s%s\n", QZ_GRAY, QZ_RESET, unescape);
      curl_free(unescape);
    }

    if (target == max2)
      printf("%s- %s%s\n", QZ_GRAY, QZ_RESET, cabuf);

    printf("%s=> %s", QZ_GRAY, QZ_RESET);
    fflush(stdout); // don't forget to flush
    fgets(uabuf, sizeof(uabuf), stdin);

    char * ocabuf = strdup(cabuf);
    uabuf[strcspn(uabuf, "\n")] = '\0';
    qz_tolower(uabuf);
    qz_tolower(cabuf);

    if (!strcasecmp(cabuf, uabuf))
      printf("%s=> correct!%s\n\n", QZ_GREEN, QZ_RESET);
    else
      printf("%s=> incorrect! it was %s%s%s\n\n", QZ_RED, QZ_IRED, ocabuf,
             QZ_RESET);

    free(ocabuf);
    curl_free(q);
    curl_free(cabuf);
  }
}
