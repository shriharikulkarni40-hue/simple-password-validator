// =========================================
// Simple Password Validator - JavaScript
// =========================================

// 1. Grab references to DOM elements
const passwordInput = document.getElementById("password-input");
const toggleBtn = document.getElementById("toggle-visibility-btn");
const toggleBtnText = document.getElementById("toggle-btn-text");
const eyeIcon = document.getElementById("eye-icon");
const eyeOffIcon = document.getElementById("eye-off-icon");

const strengthLabel = document.getElementById("strength-label");
const strengthBar = document.getElementById("strength-bar");
const strengthProgressbar = document.getElementById("strength-progressbar");

const statusBox = document.getElementById("status-box");
const statusText = document.getElementById("status-text");

const clearBtn = document.getElementById("clear-btn");

// Rule list items mapped to their validation checks
const ruleChecks = [
  {
    element: document.getElementById("rule-length"),
    test: (password) => password.length >= 8,
  },
  {
    element: document.getElementById("rule-uppercase"),
    test: (password) => /[A-Z]/.test(password),
  },
  {
    element: document.getElementById("rule-lowercase"),
    test: (password) => /[a-z]/.test(password),
  },
  {
    element: document.getElementById("rule-number"),
    test: (password) => /[0-9]/.test(password),
  },
  {
    element: document.getElementById("rule-special"),
    // Matches any character that is not a letter, number, or whitespace
    test: (password) => /[^A-Za-z0-9\s]/.test(password),
  },
];

/**
 * Updates a single rule row with a green tick (valid) or red cross (invalid).
 * @param {HTMLElement} ruleElement
 * @param {boolean} isValid
 */
function updateRuleUI(ruleElement, isValid) {
  const icon = ruleElement.querySelector(".rule-icon");

  if (isValid) {
    ruleElement.classList.remove("invalid");
    ruleElement.classList.add("valid");
    icon.textContent = "✓";
  } else {
    ruleElement.classList.remove("valid");
    ruleElement.classList.add("invalid");
    icon.textContent = "✕";
  }
}

// Backend API endpoint exposed by the C server (backend/main.c)
const BACKEND_VALIDATE_URL = "http://localhost:8080/validate";
let activeRequestController = null;

/**
 * Applies a validation result object (either from the C backend or local fallback)
 * to the existing UI elements.
 */
function applyValidationResult(password, result) {
  updateRuleUI(ruleChecks[0].element, Boolean(result.rules.minLength));
  updateRuleUI(ruleChecks[1].element, Boolean(result.rules.uppercase));
  updateRuleUI(ruleChecks[2].element, Boolean(result.rules.lowercase));
  updateRuleUI(ruleChecks[3].element, Boolean(result.rules.number));
  updateRuleUI(ruleChecks[4].element, Boolean(result.rules.special));

  // Reset classes before applying current state
  strengthLabel.className = "strength-label";
  strengthBar.className = "strength-bar";
  statusBox.className = "status-box";

  if (password.length === 0) {
    strengthLabel.textContent = "—";
    strengthLabel.classList.add("neutral");
    strengthProgressbar.setAttribute("aria-valuenow", "0");

    statusBox.classList.add("neutral");
    statusText.textContent = "Enter a password to validate";
    return;
  }

  const strengthKey = String(result.strength || "Weak").toLowerCase();
  if (strengthKey === "strong") {
    strengthLabel.textContent = "Strong";
    strengthLabel.classList.add("strong");
    strengthBar.classList.add("strong");
    strengthProgressbar.setAttribute("aria-valuenow", "100");
  } else if (strengthKey === "medium") {
    strengthLabel.textContent = "Medium";
    strengthLabel.classList.add("medium");
    strengthBar.classList.add("medium");
    strengthProgressbar.setAttribute("aria-valuenow", "66");
  } else {
    strengthLabel.textContent = "Weak";
    strengthLabel.classList.add("weak");
    strengthBar.classList.add("weak");
    strengthProgressbar.setAttribute("aria-valuenow", "33");
  }

  if (result.accepted) {
    statusBox.classList.add("accepted");
    statusText.textContent = result.message || "Accepted — Strong password!";
  } else {
    statusBox.classList.add("rejected");
    statusText.textContent = result.message || "Rejected — Meet all rules above";
  }
}

/**
 * Local fallback validation used only if the C backend server is offline.
 */
function evaluateLocally(password) {
  const rules = {
    minLength: ruleChecks[0].test(password),
    uppercase: ruleChecks[1].test(password),
    lowercase: ruleChecks[2].test(password),
    number: ruleChecks[3].test(password),
    special: ruleChecks[4].test(password),
  };

  const passedCount = Object.values(rules).filter(Boolean).length;
  let strength = "Weak";
  if (passedCount === 5) {
    strength = "Strong";
  } else if (passedCount >= 3) {
    strength = "Medium";
  }

  return {
    accepted: passedCount === 5,
    strength,
    message:
      passedCount === 5
        ? "Accepted — Strong password!"
        : "Rejected — Meet all rules above",
    rules,
  };
}

/**
 * Main validation function triggered whenever the password changes.
 * Sends the password to the C backend API and falls back locally if offline.
 */
async function validatePassword() {
  const password = passwordInput.value;

  if (activeRequestController) {
    activeRequestController.abort();
    activeRequestController = null;
  }

  if (password.length === 0) {
    applyValidationResult("", {
      accepted: false,
      strength: "Weak",
      rules: {
        minLength: false,
        uppercase: false,
        lowercase: false,
        number: false,
        special: false,
      },
    });
    return;
  }

  activeRequestController = new AbortController();

  try {
    const response = await fetch(BACKEND_VALIDATE_URL, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ password }),
      signal: activeRequestController.signal,
    });

    if (!response.ok) {
      const errorPayload = await response.json().catch(() => null);
      if (
        (response.status === 400 || response.status === 413) &&
        errorPayload &&
        errorPayload.error
      ) {
        applyValidationResult(password, {
          accepted: false,
          strength: "Weak",
          message: `Rejected — ${errorPayload.error}`,
          rules: {
            minLength: false,
            uppercase: false,
            lowercase: false,
            number: false,
            special: false,
          },
        });
        return;
      }
      throw new Error(
        (errorPayload && errorPayload.error) || "Validation request failed"
      );
    }

    const result = await response.json();
    applyValidationResult(password, result);
  } catch (error) {
    if (error.name === "AbortError") {
      return;
    }
    // Graceful fallback if the C backend server is not running yet
    applyValidationResult(password, evaluateLocally(password));
  }
}

/**
 * Toggles password visibility between hidden (dots) and plain text.
 */
function togglePasswordVisibility() {
  const isCurrentlyHidden = passwordInput.type === "password";

  if (isCurrentlyHidden) {
    passwordInput.type = "text";
    toggleBtnText.textContent = "Hide";
    toggleBtn.setAttribute("aria-label", "Hide password");
    toggleBtn.setAttribute("aria-pressed", "true");
    eyeIcon.classList.add("hidden");
    eyeOffIcon.classList.remove("hidden");
  } else {
    passwordInput.type = "password";
    toggleBtnText.textContent = "Show";
    toggleBtn.setAttribute("aria-label", "Show password");
    toggleBtn.setAttribute("aria-pressed", "false");
    eyeIcon.classList.remove("hidden");
    eyeOffIcon.classList.add("hidden");
  }
}

/**
 * Clears the input field, hides password text if shown, and resets validation UI.
 */
function clearPassword() {
  passwordInput.value = "";

  // Reset visibility back to masked password if it was visible
  if (passwordInput.type === "text") {
    togglePasswordVisibility();
  }

  validatePassword();
  passwordInput.focus();
}

// 2. Attach event listeners
passwordInput.addEventListener("input", validatePassword);
toggleBtn.addEventListener("click", togglePasswordVisibility);
clearBtn.addEventListener("click", clearPassword);

// 3. Run once on page load to initialize UI state
validatePassword();
