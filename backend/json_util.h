/* ==========================================================================
 * json_util.h - Safe JSON Request Parsing and Response Formatting
 *
 * Uses zero dynamic allocation and strictly bounds-checks all buffers.
 * Never logs or persists extracted password contents.
 * ========================================================================== */

#ifndef JSON_UTIL_H
#define JSON_UTIL_H

#include <stdbool.h>
#include <stddef.h>

#include "validator.h"

/**
 * Extracts the top-level "password" string field from a JSON object payload.
 * Returns true on success (with password stored in out_buf).
 * Returns false on malformed JSON, missing field, non-string value, or overflow,
 * wiping out_buf and writing a safe diagnostic to err_buf.
 */
bool json_extract_password(const char *json_body, char *out_buf,
                           size_t out_buf_size, char *err_buf,
                           size_t err_buf_size);

/**
 * Formats a PasswordValidationResult as a JSON response string.
 * Returns the number of bytes written (excluding NUL), or -1 on error.
 */
int json_format_validation_response(const PasswordValidationResult *result,
                                    char *out_json, size_t out_json_size);

/**
 * Formats a JSON error response: {"error":"<message>"}.
 */
int json_format_error_response(const char *error_message, char *out_json,
                               size_t out_json_size);

#endif /* JSON_UTIL_H */
