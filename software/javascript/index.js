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
