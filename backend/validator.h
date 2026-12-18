/* ==========================================================================
 * validator.h - Password Validation Core Interface
 *
 * Defines validation rules, strength levels, status codes, and secure
 * memory-wiping helpers. Never stores or logs actual password values.
 * ========================================================================== */

#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <stdbool.h>
#include <stddef.h>

#define MIN_PASSWORD_LENGTH 8
#define MAX_PASSWORD_LENGTH 128

typedef enum {
  STRENGTH_WEAK = 0,
  STRENGTH_MEDIUM = 1,
  STRENGTH_STRONG = 2
} PasswordStrength;

typedef enum {
  VALIDATION_OK = 0,
  VALIDATION_EMPTY = 1,
  VALIDATION_TOO_LONG = 2,
  VALIDATION_INVALID_CHARS = 3,
  VALIDATION_NULL_INPUT = 4
} ValidationStatus;

typedef struct {
  bool min_length;
  bool has_uppercase;
  bool has_lowercase;
  bool has_digit;
  bool has_special;
  int passed_count;
  bool accepted;
  PasswordStrength strength;
  ValidationStatus status;
} PasswordValidationResult;

/**
 * Overwrites sensitive memory (such as temporary password buffers) using a
 * volatile pointer so the compiler cannot optimize the wipe away.
 */
void secure_zero_memory(void *ptr, size_t len);

/**
 * Validates a NUL-terminated password string against all security rules.
 * Safely handles NULL, empty, oversized, and control-character inputs.
 */
PasswordValidationResult validate_password(const char *password);

/**
 * Converts a PasswordStrength enum to "Weak", "Medium", or "Strong".
 */
const char *strength_to_string(PasswordStrength strength);

/**
 * Returns a human-readable status message safe for API responses
 * (never includes the password itself).
 */
const char *validation_status_message(const PasswordValidationResult *result);

#endif /* VALIDATOR_H */
