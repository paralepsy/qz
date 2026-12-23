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

  size_t idx = 0, max = 0, score = 0, total = 0;
  yyjson_val * result = NULL;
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

    yyjson_val * difficulty = yyjson_obj_get(result, "difficulty");
    const char * dif = yyjson_get_str(difficulty);
    if (!difficulty || !yyjson_is_str(difficulty) ||
        (args.difficulty && args.file && strcmp(dif, args.difficulty)))
      continue;

    yyjson_val * category = yyjson_obj_get(result, "category");
    const char * cat = yyjson_get_str(category);
    if (!category || !yyjson_is_str(category) ||
        (args.category && args.file && strcmp(cat, args.category)))
      continue;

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

    char * cabuf = qz_unescape(yyjson_get_str(correct_answer));

    size_t idx2 = 0, max2 = 0,
           target = rand() % (yyjson_arr_size(incorrect_answers) + 1);
    yyjson_val * incorrect_answer = NULL;

    char * q = qz_unescape(yyjson_get_str(question));
    cat = cat ? qz_unescape(cat) : NULL;
    dif = dif ? qz_unescape(dif) : NULL;
    printf("%s%s %s[%s%s%s%s] [%s]%s\n", QZ_CYAN, q, QZ_GRAY, QZ_IGRAY,
           cat ? cat : "?", QZ_RESET, QZ_GRAY, dif ? dif : "?", QZ_RESET);
    curl_free(q);
    if (cat)
      curl_free((void *)cat);

    int i = 0;
    yyjson_arr_foreach(incorrect_answers, idx2, max2, incorrect_answer) {
      i++;
      if (idx2 == target)
        printf("%s%d) %s%s\n", QZ_GRAY, i++, QZ_RESET, cabuf);
      if (!yyjson_is_str(incorrect_answer))
        continue;
      char * unescape = qz_unescape(yyjson_get_str(incorrect_answer));
      printf("%s%d) %s%s\n", QZ_GRAY, i, QZ_RESET, unescape);
      curl_free(unescape);
    }

    if (target == max2)
      printf("%s%d) %s%s\n", QZ_GRAY, i, QZ_RESET, cabuf);

    printf("%s=> %s", QZ_GRAY, QZ_RESET);
    fflush(stdout); // don't forget to flush
    fgets(uabuf, sizeof(uabuf), stdin);

    char * ocabuf = strdup(cabuf);
    uabuf[strcspn(uabuf, "\n")] = '\0';
    qz_tolower(uabuf);
    qz_tolower(cabuf);

    size_t gain = 1;
    if (!args.file && dif) {
      if (!strcmp(dif, "medium"))
        gain = 2;
      if (!strcmp(dif, "hard"))
        gain = 3;
    }
    total += gain;

    if (((atoi(uabuf) == (int)(target + 1)) ||
         (strcasecmp(uabuf, cabuf) == 0)) &&
        (score += gain))
      printf("%s=> correct, +%zu!%s\n\n", QZ_GREEN, gain, QZ_RESET);
    else
      printf("%s=> incorrect, +0! it was %s%s%s\n\n", QZ_RED, QZ_IRED, ocabuf,
             QZ_RESET);

    free(ocabuf);
    curl_free((void *)dif);
    curl_free(cabuf);
  }

  printf("%s=> you scored %zu/%zu!%s\n", QZ_CYAN, score, total, QZ_RESET);
}
