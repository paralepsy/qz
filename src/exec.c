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

  yyjson_val * response_code = yyjson_obj_get(root, "response_code");
  int res = yyjson_get_int(response_code);
  if (response_code && yyjson_is_int(response_code) && res)
    qz_error("quizfile's `response_code` is nonzero: %d", res);

  yyjson_val * results = yyjson_obj_get(root, "results");
  if (!results || !yyjson_is_arr(results))
    qz_error("quizfile does not contain the `results` array");

  size_t idx = 0, max = 0, score = 0, total = 0, wrongs = 0;
  yyjson_val * result = NULL;
  char uabuf[256] = {0};

  yyjson_arr_foreach(results, idx, max, result) {
    if (!yyjson_is_obj(result))
      qz_error("every item in `results` must be an object");

    yyjson_val * type = yyjson_obj_get(result, "type");
    const char * typ = yyjson_get_str(type);
    if (!type)
      qz_info("question %zu is missing the `type` key, continuing", idx);
    else if (!typ)
      qz_info("question %zu's `type` key is not a string, continuing", idx);
    if (args.type && (!typ || strcasecmp(typ, (args.type == QZ_TYPE_BOOLEAN)
                                                  ? "boolean"
                                                  : "multiple"))) {
      qz_info("question %zu's `type` key does not match -t/--type, skipping",
              idx);
      continue;
    }

    yyjson_val * difficulty = yyjson_obj_get(result, "difficulty");
    const char * dif = yyjson_get_str(difficulty);
    if (!difficulty)
      qz_info("question %zu is missing the `difficulty` key, continuing", idx);
    else if (!dif)
      qz_info("question %zu's `difficulty` key is not a string, continuing",
              idx);
    if (args.difficulty && (!dif || strcasecmp(args.difficulty, dif))) {
      qz_info("question %zu's `difficulty` key does not match -d/--difficulty, "
              "skipping",
              idx);
      continue;
    }

    yyjson_val * category = yyjson_obj_get(result, "category");
    const char * cat = yyjson_get_str(category);
    cat = cat ? qz_unescape(cat, args) : NULL;
    if (!category)
      qz_info("question %zu is missing the `category` key, continuing", idx);
    else if (!cat)
      qz_info("question %zu's `category` key is not a string, continuing", idx);
    if (args.category && (!cat || strcasecmp(args.category, cat))) {
      qz_info("question %zu's `category` key does not match -c/--category, "
              "skipping",
              idx);
      continue;
    }

    yyjson_val * question = yyjson_obj_get(result, "question");
    const char * que = yyjson_get_str(question);
    if (!question) {
      qz_warn("question %zu is missing the `question` key, continuing", idx);
      continue;
    } else if (!que) {
      qz_warn("question %zu's `question` key is not a string, continuing", idx);
      continue;
    }

    yyjson_val * correct_answer = yyjson_obj_get(result, "correct_answer");
    const char * cor = yyjson_get_str(correct_answer);
    if (!correct_answer) {
      qz_warn("question %zu is missing the `correct_answer` key, continuing",
              idx);
      continue;
    } else if (!cor) {
      qz_warn("question %zu's `correct_answer` key is not a string, continuing",
              idx);
      continue;
    }

    yyjson_val * incorrect_answers =
        yyjson_obj_get(result, "incorrect_answers");
    if (!incorrect_answers) {
      qz_warn("question %zu is missing the `incorrect_answers` key, continuing",
              idx);
      continue;
    } else if (!yyjson_is_arr(incorrect_answers)) {
      qz_warn(
          "question %zu's `incorrect_answers` key is not an array, continuing",
          idx);
      continue;
    }

    cor = qz_unescape(cor, args);

    size_t idx2 = 0, max2 = 0;
    yyjson_val * incorrect_answer = NULL;

    que = qz_unescape(que, args);
    printf("%s%s %s[%s%s%s%s] [%s]%s\n", QZ_CYAN, que, QZ_GRAY, QZ_IGRAY,
           cat ? cat : "?", QZ_RESET, QZ_GRAY, dif ? dif : "?", QZ_RESET);
    if (!args.file) {
      curl_free((void *)que);
      if (cat)
        curl_free((void *)cat);
    }

    size_t valid_count = 0;
    yyjson_arr_foreach(incorrect_answers, idx2, max2, incorrect_answer) {
      if (yyjson_is_str(incorrect_answer))
        valid_count++;
    }

    size_t target = rand() % (valid_count + 1);
    int i = 0;

    yyjson_arr_foreach(incorrect_answers, idx2, max2, incorrect_answer) {
      const char * inc = yyjson_get_str(incorrect_answer);
      if (!inc)
        continue;

      if ((size_t)i == target)
        printf("%s%d) %s%s\n", QZ_GRAY, ++i, QZ_RESET, cor);

      char * unescape = qz_unescape(inc, args);
      printf("%s%d) %s%s\n", QZ_GRAY, ++i, QZ_RESET, unescape);
      if (!args.file)
        curl_free(unescape);
    }

    if ((size_t)i == target)
      printf("%s%d) %s%s\n", QZ_GRAY, ++i, QZ_RESET, cor);

    printf("%s=> %s", QZ_GRAY, QZ_RESET);
    fflush(stdout); // don't forget to flush
    fgets(uabuf, sizeof(uabuf), stdin);

    char * ocor = strdup(cor);
    uabuf[strcspn(uabuf, "\n")] = '\0';
    qz_tolower(uabuf);
    qz_tolower((char *)cor);

    size_t gain = 1;
    if (!args.file && dif) {
      if (!strcasecmp(dif, "medium"))
        gain = 2;
      if (!strcasecmp(dif, "hard"))
        gain = 3;
    }
    total += gain;

    if (((atoi(uabuf) == (int)(target + 1)) || (strcasecmp(uabuf, cor) == 0)) &&
        (score += gain))
      printf("%s=> correct, %zu point(s)!%s\n\n", QZ_GREEN, gain, QZ_RESET);
    else if (++wrongs)
      printf("%s=> incorrect, no points! it was answer %zu, %s%s%s\n\n", QZ_RED,
             target + 1, QZ_IRED, ocor, QZ_RESET);

    free(ocor);
    if (!args.file)
      curl_free((void *)cor);
  }

  if (args.file || (!args.file && !strcasecmp(args.difficulty, "easy")))
    printf("%s=> you scored %zu/%zu or %.1f%%!%s\n", QZ_CYAN, score, total,
           (total == 0) ? 0.0 : ((double)score / total) * 100.0, QZ_RESET);
  else
    printf("%s=> you scored %zu/%zu or %.1f%%, with %zu/%zu correct "
           "answers!%s\n",
           QZ_CYAN, score, total,
           (total == 0) ? 0.0 : ((double)score / total) * 100.0,
           yyjson_arr_size(results) - wrongs, yyjson_arr_size(results),
           QZ_RESET);
}
