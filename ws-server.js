// --- Imports ---
const WebSocket = require('ws'); // WebSocket library
const http = require('http');    // Built-in Node.js HTTP server
const fs = require('fs');        // File system — to read index.html
const path = require('path');    // File path utilities

// --- Config ---
const PORT = 3000;
const MAX_CLIENTS = 50;           // Max simultaneous users
const HEARTBEAT_INTERVAL = 30000; // Check for dead connections every 30s

// --- HTTP Server ---
// Serves index.html when a browser visits http://<ip>:3000
const server = http.createServer((req, res) => {
  const filePath = path.join(__dirname, 'public', 'index.html');
  fs.readFile(filePath, (err, data) => {
    if (err) { res.writeHead(404); res.end('Not found'); return; }
    res.writeHead(200, { 'Content-Type': 'text/html' });
    res.end(data);
  });
});

// --- WebSocket Server ---
// Runs on top of the HTTP server — same port (3000), different protocol
const wss = new WebSocket.Server({ server });

// Stores all connected clients: Map<ws, username>
const clients = new Map();

// --- Broadcast ---
// Send a message to ALL connected clients, optionally skipping one (the sender)
function broadcast(msg, exclude = null) {
  const payload = JSON.stringify(msg);
  for (const [ws] of clients) {
    if (ws !== exclude && ws.readyState === WebSocket.OPEN) {
      ws.send(payload);
    }
  }
}

// --- Username check ---
// Prevent two users from having the same name (case-insensitive)
function isUsernameTaken(name) {
  for (const [, username] of clients) {
    if (username.toLowerCase() === name.toLowerCase()) return true;
  }
  return false;
}

// --- Heartbeat ---
// Every 30s: ping each client. If no pong comes back → they're dead → disconnect them.
// This cleans up browsers that closed without sending a disconnect event (e.g. laptop closed).
const heartbeat = setInterval(() => {
  for (const [ws] of clients) {
    if (!ws.isAlive) { ws.terminate(); continue; } // No pong last round → kill
    ws.isAlive = false; // Assume dead until pong arrives
    ws.ping();          // Send ping — browser auto-responds with pong
  }
}, HEARTBEAT_INTERVAL);

// Stop the heartbeat timer when the server shuts down
wss.on('close', () => clearInterval(heartbeat));

// --- Handle new connection ---
// Fires every time a browser opens a WebSocket connection
wss.on('connection', (ws) => {

  // Reject if server is full
  if (clients.size >= MAX_CLIENTS) {
    ws.send(JSON.stringify({ type: 'error', text: 'Server is full. Try again later.' }));
    ws.close();
    return;
  }

  ws.isAlive = true;                              // Mark as alive on connect
  ws.on('pong', () => { ws.isAlive = true; });   // Reset alive flag when pong received
  ws.on('error', () => ws.terminate());           // Clean up on network errors

  let username = null; // Not set until the user sends a 'join' message

  // --- Handle incoming messages ---
  ws.on('message', (data) => {
    let parsed;
    try { parsed = JSON.parse(data); } catch { return; } // Ignore malformed JSON

    // First message must be a join with a name
    if (!username && parsed.type === 'join') {
      const name = String(parsed.name).trim().slice(0, 32);
      if (!name) return;

      if (isUsernameTaken(name)) {
        // Tell this client the name is taken — don't add them yet
        ws.send(JSON.stringify({ type: 'error', text: `"${name}" is already taken. Choose another name.` }));
        return;
      }

      username = name;
      clients.set(ws, username); // Register in the clients map

      broadcast({ type: 'system', text: `${username} joined the chat`, ts: Date.now() }, ws); // Tell everyone else
      ws.send(JSON.stringify({ type: 'joined', name: username, count: clients.size }));        // Confirm to this client
      broadcast({ type: 'online', count: clients.size });                                      // Update online count for all

    // Subsequent messages are chat messages
    } else if (username && parsed.type === 'message') {
      const text = String(parsed.text).trim();
      if (!text || text.length > 1000) return; // Ignore empty or too-long messages
      const ts = Date.now();
      broadcast({ type: 'message', name: username, text, ts }, ws); // Send to everyone else
      ws.send(JSON.stringify({ type: 'message', name: username, text, ts, self: true })); // Echo back to sender (marked as self)
    }
  });

  // --- Handle disconnect ---
  ws.on('close', () => {
    if (username) {
      clients.delete(ws);                                                                    // Remove from clients map
      broadcast({ type: 'system', text: `${username} left the chat`, ts: Date.now() });    // Tell everyone
      broadcast({ type: 'online', count: clients.size });                                   // Update online count
    }
  });
});

// --- Start server ---
server.listen(PORT, () => {
  console.log(`Chat server running on http://0.0.0.0:${PORT}`);
});
