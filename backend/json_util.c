/* ==========================================================================
 * json_util.c - Safe JSON Request Parsing and Response Formatting
 * ========================================================================== */

#include "json_util.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void set_error(char *err_buf, size_t err_buf_size, const char *msg) {
  if (err_buf != NULL && err_buf_size > 0) {
    snprintf(err_buf, err_buf_size, "%s", msg);
  }
}

static const char *skip_ws(const char *p) {
  while (*p != '\0' && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    p++;
  }
  return p;
}

static int hex_val(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

/**
 * Parses a JSON string literal starting at *cursor (pointing to opening '"').
 * Advances *cursor past the closing '"'.
 * If out_buf is NULL, skips the string while validating syntax.
 */
static bool parse_json_string(const char **cursor, char *out_buf,
                              size_t out_buf_size, char *err_buf,
                              size_t err_buf_size) {
  const char *p = *cursor;
  if (*p != '"') {
    set_error(err_buf, err_buf_size, "Expected JSON string");
    return false;
  }
  p++; /* skip opening quote */

  size_t out_len = 0;

  while (*p != '\0' && *p != '"') {
    unsigned char ch = (unsigned char)*p;

    /* Unescaped control characters are illegal in JSON strings */
    if (ch < 0x20) {
      set_error(err_buf, err_buf_size, "Invalid control character in JSON");
      return false;
    }

    char decoded = (char)ch;

    if (ch == '\\') {
      p++;
      if (*p == '\0') {
        set_error(err_buf, err_buf_size, "Unterminated escape sequence");
        return false;
      }
      switch (*p) {
        case '"':
          decoded = '"';
          break;
        case '\\':
          decoded = '\\';
          break;
        case '/':
          decoded = '/';
          break;
        case 'b':
          decoded = '\b';
          break;
        case 'f':
          decoded = '\f';
          break;
        case 'n':
          decoded = '\n';
          break;
        case 'r':
          decoded = '\r';
          break;
        case 't':
          decoded = '\t';
          break;
        case 'u': {
          int h1 = hex_val(p[1]);
          int h2 = hex_val(p[2]);
          int h3 = hex_val(p[3]);
          int h4 = hex_val(p[4]);
          if (h1 < 0 || h2 < 0 || h3 < 0 || h4 < 0) {
            set_error(err_buf, err_buf_size, "Invalid unicode escape in JSON");
            return false;
          }
          unsigned int code =
              (unsigned int)((h1 << 12) | (h2 << 8) | (h3 << 4) | h4);
          if (code == 0) {
            set_error(err_buf, err_buf_size,
                      "NUL byte not permitted in password");
            return false;
          }
          /* Map ASCII range cleanly; non-ASCII collapses to safe marker byte */
          decoded = (code <= 0x7F) ? (char)code : (char)0x80;
          p += 4;
          break;
        }
        default:
          set_error(err_buf, err_buf_size, "Unsupported JSON escape sequence");
          return false;
      }
    }

    if (out_buf != NULL) {
      if (out_len + 1 >= out_buf_size) {
        set_error(err_buf, err_buf_size,
                  "Password exceeds maximum allowed length");
        return false;
      }
      out_buf[out_len++] = decoded;
    }

    p++;
  }

  if (*p != '"') {
    set_error(err_buf, err_buf_size, "Unterminated JSON string");
    return false;
  }

  if (out_buf != NULL) {
    out_buf[out_len] = '\0';
  }

  *cursor = p + 1;
  return true;
}

/**
 * Skips an arbitrary JSON value (used for non-"password" fields).
 */
static bool skip_json_value(const char **cursor, char *err_buf,
                            size_t err_buf_size) {
  const char *p = skip_ws(*cursor);

  if (*p == '"') {
    if (!parse_json_string(&p, NULL, 0, err_buf, err_buf_size)) {
      return false;
    }
    *cursor = p;
    return true;
  }

  if (*p == '{' || *p == '[') {
    char open = *p;
    char close = (open == '{') ? '}' : ']';
    int depth = 1;
    p++;
    while (*p != '\0' && depth > 0) {
      if (*p == '"') {
        if (!parse_json_string(&p, NULL, 0, err_buf, err_buf_size)) {
          return false;
        }
        continue;
      }
      if (*p == open) {
        depth++;
      } else if (*p == close) {
        depth--;
      }
      p++;
    }
    if (depth != 0) {
      set_error(err_buf, err_buf_size, "Malformed nested JSON structure");
      return false;
    }
    *cursor = p;
    return true;
  }

  /* Primitive (number, true, false, null) */
  const char *start = p;
  while (*p != '\0' && *p != ',' && *p != '}' && *p != ']' &&
         !isspace((unsigned char)*p)) {
    p++;
  }
  if (p == start) {
    set_error(err_buf, err_buf_size, "Expected JSON value");
    return false;
  }
  *cursor = p;
  return true;
}

bool json_extract_password(const char *json_body, char *out_buf,
                           size_t out_buf_size, char *err_buf,
                           size_t err_buf_size) {
  if (out_buf == NULL || out_buf_size == 0) {
    set_error(err_buf, err_buf_size, "Internal buffer error");
    return false;
  }
  secure_zero_memory(out_buf, out_buf_size);

  if (json_body == NULL) {
    set_error(err_buf, err_buf_size, "Request body is missing");
    return false;
  }

  const char *p = skip_ws(json_body);
  if (*p != '{') {
    set_error(err_buf, err_buf_size, "Expected JSON object body");
    return false;
  }
  p = skip_ws(p + 1);

  if (*p == '}') {
    set_error(err_buf, err_buf_size, "Missing required 'password' field");
    return false;
  }

  char key_buf[64];
  bool found_password = false;

  while (*p != '\0') {
    p = skip_ws(p);
    if (*p != '"') {
      secure_zero_memory(out_buf, out_buf_size);
      set_error(err_buf, err_buf_size, "Expected JSON key string");
      return false;
    }

    if (!parse_json_string(&p, key_buf, sizeof(key_buf), err_buf,
                           err_buf_size)) {
      /* Even if another key is longer than 64 chars, fail cleanly */
      secure_zero_memory(out_buf, out_buf_size);
      return false;
    }

    p = skip_ws(p);
    if (*p != ':') {
      secure_zero_memory(out_buf, out_buf_size);
      set_error(err_buf, err_buf_size, "Expected ':' after JSON key");
      return false;
    }
    p = skip_ws(p + 1);

    if (strcmp(key_buf, "password") == 0) {
      if (*p != '"') {
        secure_zero_memory(out_buf, out_buf_size);
        set_error(err_buf, err_buf_size,
                  "'password' field must be a JSON string");
        return false;
      }
      if (!parse_json_string(&p, out_buf, out_buf_size, err_buf,
                             err_buf_size)) {
        secure_zero_memory(out_buf, out_buf_size);
        return false;
      }
      found_password = true;
    } else {
      if (!skip_json_value(&p, err_buf, err_buf_size)) {
        secure_zero_memory(out_buf, out_buf_size);
        return false;
      }
    }

    p = skip_ws(p);
    if (*p == ',') {
      p++;
      continue;
    }
    if (*p == '}') {
      p++;
      break;
    }

    secure_zero_memory(out_buf, out_buf_size);
    set_error(err_buf, err_buf_size, "Malformed JSON object");
    return false;
  }

  p = skip_ws(p);
  if (*p != '\0') {
    secure_zero_memory(out_buf, out_buf_size);
    set_error(err_buf, err_buf_size, "Unexpected trailing content after JSON");
    return false;
  }

  if (!found_password) {
    secure_zero_memory(out_buf, out_buf_size);
    set_error(err_buf, err_buf_size, "Missing required 'password' field");
    return false;
  }

  return true;
}

static const char *status_code_string(ValidationStatus status) {
  switch (status) {
    case VALIDATION_EMPTY:
      return "empty";
    case VALIDATION_TOO_LONG:
      return "too_long";
    case VALIDATION_INVALID_CHARS:
      return "invalid_chars";
    case VALIDATION_NULL_INPUT:
      return "null_input";
    case VALIDATION_OK:
    default:
      return "ok";
  }
}

int json_format_validation_response(const PasswordValidationResult *result,
                                    char *out_json, size_t out_json_size) {
  if (result == NULL || out_json == NULL || out_json_size == 0) {
    return -1;
  }

  return snprintf(
      out_json, out_json_size,
      "{"
      "\"accepted\":%s,"
      "\"strength\":\"%s\","
      "\"passedCount\":%d,"
      "\"totalRules\":5,"
      "\"status\":\"%s\","
      "\"message\":\"%s\","
      "\"rules\":{"
      "\"minLength\":%s,"
      "\"uppercase\":%s,"
      "\"lowercase\":%s,"
      "\"number\":%s,"
      "\"special\":%s"
      "}"
      "}",
      result->accepted ? "true" : "false",
      strength_to_string(result->strength), result->passed_count,
      status_code_string(result->status), validation_status_message(result),
      result->min_length ? "true" : "false",
      result->has_uppercase ? "true" : "false",
      result->has_lowercase ? "true" : "false",
      result->has_digit ? "true" : "false",
      result->has_special ? "true" : "false");
}

int json_format_error_response(const char *error_message, char *out_json,
                               size_t out_json_size) {
  if (error_message == NULL || out_json == NULL || out_json_size == 0) {
    return -1;
  }
  return snprintf(out_json, out_json_size, "{\"error\":\"%s\"}",
                  error_message);
}
