/* ==========================================================================
 * validator.c - Password Validation Rules & Strength Evaluation
 * ========================================================================== */

#include "validator.h"

#include <ctype.h>

void secure_zero_memory(void *ptr, size_t len) {
  if (ptr == NULL || len == 0) {
    return;
  }
  volatile unsigned char *p = (volatile unsigned char *)ptr;
  while (len--) {
    *p++ = 0;
  }
}

PasswordValidationResult validate_password(const char *password) {
  PasswordValidationResult result = {
      .min_length = false,
      .has_uppercase = false,
      .has_lowercase = false,
      .has_digit = false,
      .has_special = false,
      .passed_count = 0,
      .accepted = false,
      .strength = STRENGTH_WEAK,
      .status = VALIDATION_OK,
  };

  /* 1. Guard against NULL pointer */
  if (password == NULL) {
    result.status = VALIDATION_NULL_INPUT;
    return result;
  }

  /* 2. Guard against empty string */
  if (password[0] == '\0') {
    result.status = VALIDATION_EMPTY;
    return result;
  }

  /* 3. Bounded scan to check length, invalid control chars, and character classes */
  size_t length = 0;
  while (password[length] != '\0') {
    if (length >= MAX_PASSWORD_LENGTH) {
      result.status = VALIDATION_TOO_LONG;
      return result;
    }

    unsigned char ch = (unsigned char)password[length];

    /* Reject ASCII control characters (0x00-0x1F and DEL 0x7F) */
    if (ch < 0x20 || ch == 0x7F) {
      result.status = VALIDATION_INVALID_CHARS;
      return result;
    }

    if (isupper(ch)) {
      result.has_uppercase = true;
    } else if (islower(ch)) {
      result.has_lowercase = true;
    } else if (isdigit(ch)) {
      result.has_digit = true;
    } else if (ispunct(ch) || ch >= 0x80) {
      /* Standard punctuation or non-ASCII symbol counts as special; spaces do not */
      result.has_special = true;
    }

    length++;
  }

  /* 4. Evaluate minimum length rule */
  result.min_length = (length >= MIN_PASSWORD_LENGTH);

  /* 5. Count passed rules (0 to 5) */
  if (result.min_length) {
    result.passed_count++;
  }
  if (result.has_uppercase) {
    result.passed_count++;
  }
  if (result.has_lowercase) {
    result.passed_count++;
  }
  if (result.has_digit) {
    result.passed_count++;
  }
  if (result.has_special) {
    result.passed_count++;
  }

  /* 6. Assign overall password strength */
  if (result.passed_count <= 2) {
    result.strength = STRENGTH_WEAK;
  } else if (result.passed_count <= 4) {
    result.strength = STRENGTH_MEDIUM;
  } else {
    result.strength = STRENGTH_STRONG;
  }

  /* 7. Accepted only when all 5 rules pass */
  result.accepted = (result.passed_count == 5);

  return result;
}

const char *strength_to_string(PasswordStrength strength) {
  switch (strength) {
    case STRENGTH_STRONG:
      return "Strong";
    case STRENGTH_MEDIUM:
      return "Medium";
    case STRENGTH_WEAK:
    default:
      return "Weak";
  }
}

const char *validation_status_message(const PasswordValidationResult *result) {
  if (result == NULL) {
    return "Invalid validation state";
  }

  switch (result->status) {
    case VALIDATION_NULL_INPUT:
      return "Invalid input: password field is required";
    case VALIDATION_EMPTY:
      return "Enter a password to validate";
    case VALIDATION_TOO_LONG:
      return "Rejected — Password exceeds 128 characters";
    case VALIDATION_INVALID_CHARS:
      return "Rejected — Password contains invalid control characters";
    case VALIDATION_OK:
    default:
      if (result->accepted) {
        return "Accepted — Strong password!";
      }
      return "Rejected — Meet all rules above";
  }
}
