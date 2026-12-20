#include "args.h"

#include <stdlib.h>
#include <string.h>

#include "clog.h"
#include "util.h"

#ifndef QZ_VERSION
  #error QZ_VERSION is undefined
#endif

void qz_args_version(void) { puts("qz " QZ_VERSION); }

void qz_args_help(const char * const prog) {
  qz_args_version();
  puts("simple terminal c99 quiz program with both opentdb and custom quiz "
       "support");
  printf("\n%s\n", prog);

  puts("\t-v, --version\n\t\tprint version information and quit");
  puts("\t-h, --help\n\t\tprint help information and quit");
  puts("\t-f, --file\n\t\tspecify an input quiz file instead of fetching one "
       "from OpenTDB");
  puts("\t-a, --amount\n\t\tspecify the amount of questions (>=1); if "
       "-f --file is unset, only upto 50 is allowed; defaults to 10");
  puts("\t-c, --category\n\t\tspecify the category; if it loosely matches a "
       "OpenTDB category, we specify it to the API too; empty by default");
  puts("\t-t, --type\n\t\tspecify the type of question: multiple, boolean, "
       "or both (default)");
  puts("\t-d, --difficulty\n\t\tspecify the difficulty; if it loosely matches "
       "easy, medium (default), or hard, we specify it to the API too");
  puts("\t-l, --logging\n\t\tspecify the logging level; none, debug, "
       "info (default), warn, or error");

#ifdef QZ_OFFLINE
  puts("\nNOTE: this build does not support fetching quizzes from OpenTDB");
#endif
}

qz_args qz_args_parse(const int argc, char ** argv) {
  qz_args args = {.amount = 10, .difficulty = strdup("medium")};

  for (int i = 1; i < argc; i++) {
    const char * const arg = argv[i];

    if (!strcmp(arg, "-v") || !strcmp(arg, "--version")) {
      qz_args_version();
      exit(EXIT_SUCCESS);
    } else if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) {
      qz_args_help(argv[0]);
      exit(EXIT_SUCCESS);
    } else if (!strcmp(arg, "-f") || !strcmp(arg, "--file")) {
      if (i + 1 >= argc)
        qz_fatal("expected parameter after -f --file");

      args.file = argv[++i];
    } else if (!strcmp(arg, "-a") || !strcmp(arg, "--amount")) {
      if (i + 1 >= argc)
        qz_fatal("expected parameter after -a --amount");

      const char * const next = argv[++i];
      args.amount = atoi(next);
      if (!args.amount || args.amount > 50)
        qz_fatalf("invalid parameter after -a --amount instead of 1-%s: %s",
                  args.file ? "..." : "50", next);
    } else if (!strcmp(arg, "-c") || !strcmp(arg, "--category")) {
      if (i + 1 >= argc)
        qz_fatal("expected parameter after -c --category");

      args.category = argv[++i];
    } else if (!strcmp(arg, "-t") || !strcmp(arg, "--type")) {
      if (i + 1 >= argc)
        qz_fatal("expected parameter after -t --type");

      const char * const param = argv[++i];
      if (!strcmp(param, "both"))
        args.type = QZ_TYPE_BOTH;
      else if (!strcmp(param, "multiple"))
        args.type = QZ_TYPE_MULTIPLE;
      else if (!strcmp(param, "boolean"))
        args.type = QZ_TYPE_BOOLEAN;
      else
        qz_fatalf("invalid parameter after -t --type instead of both, boolean, "
                  "or multiple: %s",
                  param);
    } else if (!strcmp(arg, "-d") || !strcmp(arg, "--difficulty")) {
      if (i + 1 >= argc)
        qz_fatal("expected parameter after -d --difficulty");

      args.difficulty = argv[i++];
    } else if (!strcmp(arg, "-l") || !strcmp(arg, "--logging")) {
      if (i + 1 >= argc)
        qz_fatal("expected parameter after -l --logging");

      const char * const param = argv[++i];
      if (!strcmp(param, "none"))
        qz_priority = CLOG_PRIORITY_NONE;
      else if (!strcmp(param, "debug"))
        qz_priority = CLOG_PRIORITY_DEBUG;
      else if (!strcmp(param, "info"))
        qz_priority = CLOG_PRIORITY_INFO;
      else if (!strcmp(param, "warn"))
        qz_priority = CLOG_PRIORITY_WARN;
      else if (!strcmp(param, "error"))
        qz_priority = CLOG_PRIORITY_ERROR;
      else
        qz_fatalf("invalid parameter after -l --logging instead of none, "
                  "debug, info, warn or error: %s",
                  param);
    } else
      qz_fatalf("encountered unrecognized argument: %s", arg);
  }

#ifdef QZ_OFFLINE
  if (!args.file)
    qz_fatal("a file was not supplied and this build does not have online "
             "capabilities");
#endif

  printf("category=%s\namount=%d\ndifficulty=%s\nfile=%s\n", args.category,
         args.amount, args.difficulty, args.file);

  return args;
}
