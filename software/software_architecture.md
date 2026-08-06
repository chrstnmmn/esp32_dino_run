index.html

```c
<!doctype html>
<html lang="en">
	<head>
		<meta charset="UTF-8" />
		<meta
			name="viewport"
			content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no"
		/>
		<title>Dino Run Controller</title>
		<link
			rel="stylesheet"
			href="https://fonts.googleapis.com/css2?family=Inter:wght@600;800;900&display=swap"
		/>
		<link rel="stylesheet" href="../css/stylesheet.css" />
	</head>
	<body>
		<div id="registration-modal" class="modal-overlay">
			<div class="modal-title">
				<div class="enter-username">Enter Username</div>
				<div class="user-name-form">
					<div class="name-input-parent">
						<input
							type="text"
							id="username-input"
							class="name-input"
							placeholder="Your Name"
							maxlength="12"
							autocomplete="off"
						/>
						<button id="btn-register" class="join-button">
							<span class="join-game">Join Game</span>
						</button>
					</div>
				</div>
			</div>
		</div>

		<div id="controller-container" class="controller-container hidden">
			<div class="score-container">
				<span class="score-label">Score:</span>
				<span id="score-value" class="score-value">0</span>
			</div>

			<div class="control-buttons">
				<div id="btn-jump" class="jump-button">
					<div class="jump">JUMP</div>
				</div>
				<div id="btn-crouch" class="crouch-button">
					<div class="jump">CROUCH</div>
				</div>
			</div>
		</div>

		<script src="../javascript/index.js"></script>
	</body>
</html>
```

stylesheet.css

```c
* {
	box-sizing: border-box;
	margin: 0;
	padding: 0;
	-webkit-touch-callout: none;
	-webkit-user-select: none;
	user-select: none;
}

body {
	background-color: #000000;
	height: 100vh;
	height: 100dvh;
	width: 100vw;
	overflow: hidden;
	touch-action: none;
	display: flex;
	justify-content: center;
	align-items: center;
	font-family:
		"Inter",
		-apple-system,
		BlinkMacSystemFont,
		"Segoe UI",
		Roboto,
		sans-serif;
}

/* Visibility State Modifier */
.hidden {
	display: none !important;
}

/* ==========================================
   1. Registration Modal View
   ========================================== */
.modal-overlay {
	position: fixed;
	top: 0;
	left: 0;
	width: 100vw;
	height: 100vh;
	background-color: #000000;
	display: flex;
	justify-content: center;
	align-items: center;
	z-index: 100;
}

.modal-title {
	width: 365px;
	max-width: 90%;
	display: flex;
	flex-direction: column;
	align-items: center;
	gap: 8px;
	text-align: center;
	color: #d9d9d9;
}

.enter-username {
	align-self: stretch;
	font-size: 32px;
	font-weight: 800;
}

.user-name-form {
	align-self: stretch;
	height: 161px;
	border-radius: 20px;
	background-color: #d9d9d9;
	display: flex;
	flex-direction: column;
	align-items: flex-start;
	padding: 16px 15px 15px;
	box-sizing: border-box;
	font-size: 20px;
}

.name-input-parent {
	width: 100%;
	display: flex;
	flex-direction: column;
	align-items: flex-start;
	gap: 12px;
}

input.name-input {
	align-self: stretch;
	height: 51px;
	border-radius: 10px;
	background-color: rgba(0, 0, 0, 0.2);
	border: none;
	outline: none;
	color: rgba(0, 0, 0, 0.8);
	font-family: "Inter", sans-serif;
	font-size: 20px;
	font-weight: 600;
	text-align: center;
	padding: 0 15px;
	box-sizing: border-box;
}

input.name-input::placeholder {
	color: rgba(0, 0, 0, 0.4);
}

button.join-button {
	align-self: stretch;
	height: 67px;
	border-radius: 10px;
	background-color: rgba(0, 0, 0, 0.5);
	border: none;
	display: flex;
	align-items: center;
	justify-content: center;
	box-sizing: border-box;
	cursor: pointer;
	-webkit-tap-highlight-color: transparent;
	transition:
		background-color 0.1s ease,
		transform 0.05s ease;
}

button.join-button:active {
	background-color: rgba(0, 0, 0, 0.7);
	transform: scale(0.98);
}

.join-game {
	font-weight: 900;
	font-size: 32px;
	color: #d9d9d9;
	font-family: "Inter", sans-serif;
}

/* ==========================================
   2. Controller View
   ========================================== */
.controller-container {
	width: 100%;
	max-width: 412px;
	display: flex;
	flex-direction: column;
	justify-content: center;
	align-items: center;
	padding: 20px;
	gap: 38px;
}

.score-container {
	display: flex;
	justify-content: center;
	align-items: center;
	gap: 38px;
	color: #d9d9d9;
	font-size: 36px;
	font-weight: 800;
}

.score-value {
	text-align: right;
}

.control-buttons {
	width: 100%;
	display: flex;
	flex-direction: column;
	align-items: center;
	gap: 12px;
	text-align: center;
	font-size: 55px;
	color: rgba(0, 0, 0, 0.2);
	font-family: "Inter", sans-serif;
}

.jump-button {
	align-self: stretch;
	height: 122px;
	border-radius: 20px;
	background-color: #d9d9d9;
	display: flex;
	align-items: center;
	justify-content: center;
	padding: 28px 67px 27px;
	box-sizing: border-box;
	cursor: pointer;
	-webkit-tap-highlight-color: transparent;
}

.jump {
	font-weight: 800;
}

.crouch-button {
	align-self: stretch;
	height: 90px;
	border-radius: 20px;
	background-color: #d9d9d9;
	display: flex;
	align-items: center;
	justify-content: center;
	padding: 21px 57px 21px 58px;
	box-sizing: border-box;
	font-size: 40px;
	cursor: pointer;
	-webkit-tap-highlight-color: transparent;
}

.jump-button:active,
.crouch-button:active {
	opacity: 0.8;
	transform: scale(0.98);
}
```

index.js

```c
let currentPlayer = null;
let ws = null;

// DOM References (Initialized on DOMContentLoaded)
let registrationModal = null;
let controllerContainer = null;
let usernameInput = null;
let btnRegister = null;
let jumpBtn = null;
let crouchBtn = null;
let scoreValueEl = null;

document.addEventListener("DOMContentLoaded", () => {
	// Bind DOM Elements
	registrationModal = document.getElementById("registration-modal");
	controllerContainer = document.getElementById("controller-container");
	usernameInput = document.getElementById("username-input");
	btnRegister = document.getElementById("btn-register");
	jumpBtn = document.getElementById("btn-jump");
	crouchBtn = document.getElementById("btn-crouch");
	scoreValueEl = document.getElementById("score-value");

	// Check Registration & Auth
	checkPlayerRegistration();

	// Allow clicking button OR pressing Enter on mobile keyboard
	if (btnRegister) {
		btnRegister.addEventListener("click", registerPlayer);
	}
	if (usernameInput) {
		usernameInput.addEventListener("keydown", (e) => {
			if (e.key === "Enter") registerPlayer();
		});
	}

	// Connect to WebSocket Server
	connectWebSocket();

	// Bind Low-Latency Touch + Mouse Controls
	bindInputControl(jumpBtn, "JUMP");
	bindInputControl(crouchBtn, "CROUCH");
});

// --- View Controllers ---
function showControllerView() {
	if (registrationModal) registrationModal.classList.add("hidden");
	if (controllerContainer) controllerContainer.classList.remove("hidden");
}

function showRegistrationView() {
	if (registrationModal) registrationModal.classList.remove("hidden");
	if (controllerContainer) controllerContainer.classList.add("hidden");
}

// --- WebSocket Connection ---
function connectWebSocket() {
	const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
	const wsUrl = `${protocol}//${window.location.host}`;

	ws = new WebSocket(wsUrl);

	ws.onopen = () => {
		console.log("⚡ Connected to Game WebSocket Server!");
	};

	ws.onmessage = (event) => {
		try {
			const data = JSON.parse(event.data);
			// Update HUD score if server/ESP32 broadcasts a score
			if (data.type === "SCORE" && scoreValueEl) {
				scoreValueEl.textContent = data.score;
			}
		} catch (err) {
			// Non-JSON message ignore
		}
	};

	ws.onclose = () => {
		console.warn("⚠️ WebSocket disconnected. Reconnecting in 2s...");
		setTimeout(connectWebSocket, 2000);
	};

	ws.onerror = (err) => {
		console.error("WebSocket Error:", err);
	};
}

// --- Low Latency Inputs (With Sticky-Button Protection) ---
function bindInputControl(element, actionName) {
	if (!element) return;

	const sendInput = (state) => {
		if (ws && ws.readyState === WebSocket.OPEN) {
			ws.send(
				JSON.stringify({
					type: "INPUT",
					button: actionName,
					state: state,
					playerId: currentPlayer ? currentPlayer.id : null,
					username: currentPlayer ? currentPlayer.username : "Guest",
				}),
			);
		}
	};

	const handlePressDown = (e) => {
		if (e.type.startsWith("touch")) e.preventDefault(); // Prevents touch delay & scrolling
		element.classList.add("active");
		if (navigator.vibrate) navigator.vibrate(10);
		sendInput("DOWN");
	};

	const handlePressUp = (e) => {
		if (e.type.startsWith("touch")) e.preventDefault();
		if (element.classList.contains("active")) {
			element.classList.remove("active");
			sendInput("UP");
		}
	};

	// 1. Mobile Touch Events (Including touchcancel if finger slides off)
	element.addEventListener("touchstart", handlePressDown, { passive: false });
	element.addEventListener("touchend", handlePressUp, { passive: false });
	element.addEventListener("touchcancel", handlePressUp, { passive: false });

	// 2. Desktop Mouse Events (Including mouseleave if cursor drags out)
	element.addEventListener("mousedown", handlePressDown);
	element.addEventListener("mouseup", handlePressUp);
	element.addEventListener("mouseleave", handlePressUp);
}

// --- Auth & Player Session Management ---
async function checkPlayerRegistration() {
	const savedPlayerId = localStorage.getItem("dino_player_id");

	if (savedPlayerId) {
		try {
			const res = await fetch("/api/register", {
				method: "POST",
				headers: { "Content-Type": "application/json" },
				body: JSON.stringify({ player_id: savedPlayerId }),
			});
			const data = await res.json();

			if (data.success) {
				currentPlayer = { id: data.player_id, username: data.username };
				showControllerView();
				return;
			} else {
				// Session expired or server restarted -> clear invalid ID
				localStorage.removeItem("dino_player_id");
			}
		} catch (err) {
			console.warn("[AUTH] Server unreachable.");
		}
	}

	showRegistrationView();
}

async function registerPlayer() {
	if (!usernameInput) return;
	const name = usernameInput.value.trim();
	if (!name) return alert("Please enter your name");

	try {
		const res = await fetch("/api/register", {
			method: "POST",
			headers: { "Content-Type": "application/json" },
			body: JSON.stringify({ username: name }),
		});
		const data = await res.json();

		if (data.success) {
			localStorage.setItem("dino_player_id", data.player_id);
			currentPlayer = { id: data.player_id, username: data.username };
			showControllerView();
		}
	} catch (err) {
		alert(
			"Server error. Make sure you are connected to the laptop hotspot!",
		);
	}
}
```