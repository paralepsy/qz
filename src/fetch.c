#include <curl/curl.h>
#include <curl/urlapi.h>

#include "args.h"
#include "sds.h"
#include "util.h"
#include "yyjson.h"

size_t qz_write(char * buffer, size_t size, size_t nmemb, void * s) {
  size_t totbyt = nmemb * size;
  sds * res = (sds *)s;
  *res = sdscatlen(*res, buffer, totbyt);
  return totbyt;
}

yyjson_doc * qz_json(qz_args args) {
#ifndef QZ_OFFLINE
  if (args.file) {
#endif
    yyjson_read_err err = {0};
    yyjson_doc * doc = yyjson_read_file(args.file,
                                        YYJSON_READ_ALLOW_COMMENTS |
                                            YYJSON_READ_ALLOW_TRAILING_COMMAS,
                                        NULL, &err);

    if (!doc)
      qz_fatalf("(yy)json read error (%u): %s at position %zu\n", err.code,
                err.msg, err.pos);

    return doc;
#ifndef QZ_OFFLINE
  }

  CURLU * url = curl_url();
  if (!url)
    qz_fatal("failed to dynamically generate URL");

  curl_url_set(url, CURLUPART_URL, "https://opentdb.com/api.php?encode=url3986",
               0);

  char buf[sizeof("difficulty=medium")] = {0}; // this is the longest possible
  snprintf(buf, sizeof(buf), "amount=%u", args.amount);
  curl_url_set(url, CURLUPART_QUERY, buf, CURLU_APPENDQUERY);

  if (args.difficulty &&
      qz_regex_match("^(easy|medium|hard)$", args.difficulty)) {
    qz_tolower(args.difficulty);
    snprintf(buf, sizeof(buf), "difficulty=%s", args.difficulty);
    curl_url_set(url, CURLUPART_QUERY, buf, CURLU_APPENDQUERY);
  }

  if (args.type && args.type != QZ_TYPE_BOTH) {
    if (args.type == QZ_TYPE_BOOLEAN)
      curl_url_set(url, CURLUPART_QUERY, "type=boolean", CURLU_APPENDQUERY);
    else if (args.type == QZ_TYPE_MULTIPLE) // why not just `else`? hackers
      curl_url_set(url, CURLUPART_QUERY, "type=multiple", CURLU_APPENDQUERY);
  }

  unsigned int cat = qz_validcat(args.category);
  if (cat) {
    snprintf(buf, sizeof(buf), "category=%u", cat);
    curl_url_set(url, CURLUPART_QUERY, buf, CURLU_APPENDQUERY);
  }

  curl_global_init(CURL_GLOBAL_ALL);
  CURL * curl = curl_easy_init();

  if (!curl)
    qz_fatal("failed to initialize curl");

  curl_easy_setopt(curl, CURLOPT_CURLU, url);

  sds s = sdsempty();
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, qz_write);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &s);

  CURLcode res = curl_easy_perform(curl);
  long code = 0;

  if (res || curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code) ||
      code != 200)
    qz_fatalf("failed to query opentdb: HTTP %ld", code);

  curl_easy_cleanup(curl);
  curl_global_cleanup();

  yyjson_read_err err = {0};
  yyjson_doc * doc = yyjson_read_opts(s, sdslen(s),
                                      YYJSON_READ_ALLOW_COMMENTS |
                                          YYJSON_READ_ALLOW_TRAILING_COMMAS,
                                      NULL, &err);

  if (!doc)
    qz_fatalf("(yy)json read error (%u): %s at position %zu\n", err.code,
              err.msg, err.pos);

  puts(s);
  sdsfree(s);
  return doc;
#endif
}
