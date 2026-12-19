const loginView = document.getElementById("login-view");
const portalView = document.getElementById("portal-view");
const loginForm = document.getElementById("login-form");
const examIdInput = document.getElementById("examId");
const passwordInput = document.getElementById("password");
const togglePasswordBtn = document.getElementById("toggle-password");
const submitBtn = document.getElementById("submit-btn");
const statusMessage = document.getElementById("status-message");
const logoutBtn = document.getElementById("logout-btn");
const startBtn = document.getElementById("start-btn");

function showAlert(message, type) {
  statusMessage.textContent = message;
  statusMessage.className = `alert ${type}`;
  statusMessage.hidden = false;
}

function clearAlert() {
  statusMessage.hidden = true;
  statusMessage.textContent = "";
}

togglePasswordBtn.addEventListener("click", () => {
  const isHidden = passwordInput.type === "password";
  passwordInput.type = isHidden ? "text" : "password";
  togglePasswordBtn.textContent = isHidden ? "Hide" : "Show";
});

loginForm.addEventListener("submit", async (event) => {
  event.preventDefault();
  clearAlert();

  const examId = examIdInput.value.trim();
  const password = passwordInput.value;

  if (!examId || !password) {
    showAlert("Please enter both your Candidate ID and password.", "error");
    return;
  }

  submitBtn.disabled = true;
  submitBtn.textContent = "Verifying...";

  try {
    const response = await fetch("/api/login", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ examId, password })
    });

    const data = await response.json();

    if (!response.ok || !data.success) {
      showAlert(data.message || "Authentication failed.", "error");
      return;
    }

    document.getElementById("candidate-name").textContent = data.name;
    document.getElementById("candidate-id").textContent = data.examId;
    document.getElementById("candidate-course").textContent = data.course;
    document.getElementById("candidate-duration").textContent = data.duration;

    loginView.hidden = true;
    portalView.hidden = false;
  } catch (error) {
    showAlert("Unable to reach the examination server. Please try again.", "error");
  } finally {
    submitBtn.disabled = false;
    submitBtn.textContent = "Proceed to Examination";
  }
});

startBtn.addEventListener("click", () => {
  alert("Examination session initialized. Good luck.");
});

logoutBtn.addEventListener("click", () => {
  loginForm.reset();
  clearAlert();
  portalView.hidden = true;
  loginView.hidden = false;
  examIdInput.focus();
});
