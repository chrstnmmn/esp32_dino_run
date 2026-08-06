server.js

```c
const express = require("express");
const http = require("http");
const { WebSocketServer } = require("ws");
const path = require("path");
const os = require("os");
const crypto = require("crypto");

const app = express();
const server = http.createServer(app);
const wss = new WebSocketServer({ server });

const PORT = 3000;

// 1. Traffic Logger
app.use((req, res, next) => {
	console.log(`[HTTP ${req.method}] ${req.url}`);
	next();
});

app.use(express.json());

// 2. Resolve Path to software directory
const softwareDir = path.join(__dirname, "../software");
const indexPath = path.join(softwareDir, "html/index.html");

// Serve static assets (CSS, JS, fonts)
app.use(express.static(softwareDir));

// 3. Fail-Safe Route Handler (Maps root / and common paths directly to index.html)
app.get(
	["/", "/index.html", "/html/index.html", "/software/html/index.html"],
	(req, res) => {
		res.sendFile(indexPath);
	},
);

// In-Memory Player Database
const players = {};

// Player Registration API
app.post("/api/register", (req, res) => {
	const { username, player_id } = req.body;

	if (player_id) {
		if (players[player_id]) {
			return res.json({
				success: true,
				player_id: player_id,
				username: players[player_id].username,
			});
		} else {
			return res.json({ success: false, reason: "Session expired" });
		}
	}

	if (!username || username.trim() === "") {
		return res.status(400).json({ error: "Username required" });
	}

	const newPlayerId = "usr_" + crypto.randomBytes(4).toString("hex");
	players[newPlayerId] = { username: username.trim(), createdAt: new Date() };

	console.log(`Registered Player: ${username.trim()} (${newPlayerId})`);

	return res.json({
		success: true,
		player_id: newPlayerId,
		username: username.trim(),
	});
});

// Real-Time WebSocket Relay
wss.on("connection", (ws, req) => {
	const clientIP = req.socket.remoteAddress;
	console.log(`[WEBSOCKET CONNECTED] Client: ${clientIP}`);

	ws.on("message", (message) => {
		try {
			const data = JSON.parse(message);
			if (data.type === "INPUT") {
				console.log(
					`[INPUT RECEIVED] Button: ${data.button} | State: ${data.state} | Player: ${data.username || "Guest"}`,
				);
			}

			wss.clients.forEach((client) => {
				if (client !== ws && client.readyState === 1) {
					client.send(JSON.stringify(data));
				}
			});
		} catch (err) {
			console.error("Error parsing WS message:", err);
		}
	});

	ws.on("close", () => {
		console.log(`[WEBSOCKET DISCONNECTED] Client: ${clientIP}`);
	});
});

function getLocalIP() {
	const interfaces = os.networkInterfaces();
	for (const devName in interfaces) {
		const iface = interfaces[devName];
		for (let i = 0; i < iface.length; i++) {
			const alias = iface[i];
			if (alias.family === "IPv4" && !alias.internal) {
				return alias.address;
			}
		}
	}
	return "localhost";
}

server.listen(PORT, "0.0.0.0", () => {
	const localIP = getLocalIP();
	console.log(`====================================================`);
	console.log(`Dino Controller Server is Active!`);
	console.log(`Simply open: http://${localIP}:${PORT}`);
	console.log(`====================================================`);
});

```
