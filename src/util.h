#ifndef QZ_UTIL_H
#define QZ_UTIL_H

// IWYU pragma: begin_exports
#include <ctype.h>
#include <regex.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "clog.h"
// IWYU pragma: end_exports

extern int qz_priority;

#define qz_fatal(format)                                                       \
  (clogp(clog_error, qz_priority, format), exit(EXIT_FAILURE))

#define qz_fatalf(format, ...)                                                 \
  (clogp(clog_error, qz_priority, format, __VA_ARGS__), exit(EXIT_FAILURE))

static inline bool qz_regex_match(const char * const pattern,
                                  const char * const text) {
  regex_t regex = {0};
  regmatch_t matches[1] = {0};

  if (regcomp(&regex, pattern, REG_EXTENDED | REG_ICASE | REG_NOSUB))
    qz_fatalf("failed to compile regex: %s", pattern);

  bool out = false;
  if (!regexec(&regex, text, 1, matches, 0))
    out = true;

  regfree(&regex);
  return out;
}

// this is some real bullshit
static inline void qz_tolower(char * target) {
  for (; *target; target++)
    *target = (char)tolower((unsigned char)*target);
}

static inline unsigned int qz_validcat(const char * const cat) {
  if (!cat)
    return 0;
  if (!strcasecmp(cat, "General Knowledge"))
    return 9;
  if (!strcasecmp(cat, "Entertainment: Books"))
    return 10;
  if (!strcasecmp(cat, "Entertainment: Film"))
    return 11;
  if (!strcasecmp(cat, "Entertainment: Music"))
    return 12;
  if (!strcasecmp(cat, "Entertainment: Musicals & Theatres"))
    return 13;
  if (!strcasecmp(cat, "Entertainment: Television"))
    return 14;
  if (!strcasecmp(cat, "Entertainment: Video Games"))
    return 15;
  if (!strcasecmp(cat, "Entertainment: Board Games"))
    return 16;
  if (!strcasecmp(cat, "Science & Nature"))
    return 17;
  if (!strcasecmp(cat, "Science: Computers"))
    return 18;
  if (!strcasecmp(cat, "Science: Mathematics"))
    return 19;
  if (!strcasecmp(cat, "Mythology"))
    return 20;
  if (!strcasecmp(cat, "Sports"))
    return 21;
  if (!strcasecmp(cat, "Geography"))
    return 22;
  if (!strcasecmp(cat, "History"))
    return 23;
  if (!strcasecmp(cat, "Politics"))
    return 24;
  if (!strcasecmp(cat, "Art"))
    return 25;
  if (!strcasecmp(cat, "Celebrities"))
    return 26;
  if (!strcasecmp(cat, "Animals"))
    return 27;
  if (!strcasecmp(cat, "Vehicles"))
    return 28;
  if (!strcasecmp(cat, "Entertainment: Comics"))
    return 29;
  if (!strcasecmp(cat, "Science: Gadgets"))
    return 30;
  if (!strcasecmp(cat, "Entertainment: Japanese Anime & Manga"))
    return 31;
  if (!strcasecmp(cat, "Entertainment: Cartoon & Animations"))
    return 32;
  return 0;
}

#endif
