/* ==========================================================================
 * main.c - Entry Point for Simple Password Validator C Backend
 *
 * Modes:
 *   1. Default HTTP API server mode (listens on port 8080, or --port <N>)
 *   2. Self-test mode (--test) to verify all validation & JSON edge cases
 * ========================================================================== */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "http_server.h"
#include "json_util.h"
#include "validator.h"

static int run_self_tests(void) {
  PasswordValidationResult res;

  /* 1. NULL input */
  res = validate_password(NULL);
  assert(!res.accepted);
  assert(res.status == VALIDATION_NULL_INPUT);
  assert(res.strength == STRENGTH_WEAK);

  /* 2. Empty string */
  res = validate_password("");
  assert(!res.accepted);
  assert(res.status == VALIDATION_EMPTY);
  assert(res.passed_count == 0);

  /* 3. Weak password ("abc") */
  res = validate_password("abc");
  assert(!res.accepted);
  assert(res.status == VALIDATION_OK);
  assert(res.has_lowercase && !res.has_uppercase && !res.has_digit &&
         !res.has_special && !res.min_length);
  assert(res.passed_count == 1);
  assert(res.strength == STRENGTH_WEAK);

  /* 4. Medium password ("Abcdefg1") */
  res = validate_password("Abcdefg1");
  assert(!res.accepted);
  assert(res.min_length && res.has_uppercase && res.has_lowercase &&
         res.has_digit && !res.has_special);
  assert(res.passed_count == 4);
  assert(res.strength == STRENGTH_MEDIUM);

  /* 5. Strong password ("Abcdefg1!") */
  res = validate_password("Abcdefg1!");
  assert(res.accepted);
  assert(res.min_length && res.has_uppercase && res.has_lowercase &&
         res.has_digit && res.has_special);
  assert(res.passed_count == 5);
  assert(res.strength == STRENGTH_STRONG);

  /* 6. Invalid control character */
  res = validate_password("Abcdefg1!\n");
  assert(!res.accepted);
  assert(res.status == VALIDATION_INVALID_CHARS);

  /* 7. Oversized password (> 128 chars) */
  char long_pw[MAX_PASSWORD_LENGTH + 5];
  memset(long_pw, 'A', sizeof(long_pw) - 1);
  long_pw[sizeof(long_pw) - 1] = '\0';
  res = validate_password(long_pw);
  assert(!res.accepted);
  assert(res.status == VALIDATION_TOO_LONG);
  secure_zero_memory(long_pw, sizeof(long_pw));

  /* 8. JSON extraction & response formatting */
  char extracted[MAX_PASSWORD_LENGTH + 2];
  char err[128];
  assert(json_extract_password("{\"password\":\"Abc\\\"123!\"}", extracted,
                               sizeof(extracted), err, sizeof(err)));
  assert(strcmp(extracted, "Abc\"123!") == 0);
  res = validate_password(extracted);
  secure_zero_memory(extracted, sizeof(extracted));
  assert(res.accepted && res.strength == STRENGTH_STRONG);

  /* Malformed & non-string JSON rejected safely */
  assert(!json_extract_password("{\"password\":123}", extracted,
                                sizeof(extracted), err, sizeof(err)));
  assert(!json_extract_password("{}", extracted, sizeof(extracted), err,
                                sizeof(err)));
  assert(!json_extract_password("{bad json", extracted, sizeof(extracted), err,
                                sizeof(err)));

  printf("All C backend self-tests passed!\n");
  return 0;
}

int main(int argc, char *argv[]) {
  int port = DEFAULT_SERVER_PORT;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--test") == 0) {
      return run_self_tests();
    } else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
      port = atoi(argv[++i]);
      if (port <= 0 || port > 65535) {
        fprintf(stderr, "Error: Invalid port number. Use 1-65535.\n");
        return 1;
      }
    } else {
      fprintf(stderr, "Usage: %s [--port <port>] [--test]\n", argv[0]);
      return 1;
    }
  }

  return start_http_server(port);
}
