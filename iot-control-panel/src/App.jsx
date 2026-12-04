import React, { useState, useEffect } from "react";
import mqtt from "mqtt";
import "./App.css";

// Configure default states based on your C++ cluster credentials
const DEFAULT_CONFIG = {
  broker: "p07da41d.ala.us-east-1.emqxsl.com",
  port: 8084, // Secure WebSockets port for your EMQX Cloud cluster
  username: "ogingerich5354",
  password: "5354",
};

export default function App() {
  const [config, setConfig] = useState(DEFAULT_CONFIG);
  const [targetDevice, setTargetDevice] = useState("ppatel4567");
  const [streamTopic, setStreamTopic] = useState("");

  const [client, setClient] = useState(null);
  const [status, setStatus] = useState("Disconnected");
  const [discoveredTopics, setDiscoveredTopics] = useState([]);
  const [searchQuery, setSearchQuery] = useState("");

  // Filters out topics that do not match the user's search text (case-insensitive)
  const filteredTopics = discoveredTopics.filter((topic) =>
    topic.toLowerCase().includes(searchQuery.toLowerCase())
  );


  // Handle network traffic binding safely within React lifecycle hooks
  useEffect(() => {
    if (!client) return;

    console.log("MQTT Client instance initialized. Registering event listeners...", client);

    client.on("connect", () => {
      console.log("✓ SUCCESS: Connected to EMQX Cloud Broker securely via WebSockets!");
      setStatus("Connected Securely");
      client.subscribe("SENG3030/#", (err) => {
        if (err) console.error("Subscription error:", err);
        else console.log("Successfully subscribed to discovery topic: SENG3030/#");
      });
    });

    client.on("message", (topic, message) => {
      console.log(`Received incoming network stream -> Topic: ${topic}`);
      setDiscoveredTopics((prev) =>
        prev.includes(topic) ? prev : [...prev, topic].sort()
      );
    });

    client.on("error", (err) => {
      console.error("❌ MQTT Client Socket Error:", err);
      setStatus("Connection Failed");
    });

    client.on("close", () => {
      console.warn("⚠️ MQTT Connection closed by broker.");
      setStatus("Disconnected");
    });

    client.on("reconnect", () => {
      console.log("🔄 Attempting to reconnect to broker...");
      setStatus("Connecting...");
    });

    return () => {
      client.end();
    };
  }, [client]);


  const connectMqtt = () => {
    setStatus("Connecting...");

    // WebSockets target path URL format required for EMQX secure connections
    const connectUrl = `wss://${config.broker}:${config.port}/mqtt`;

    const options = {
      clientId: `react_control_panel_${Math.random().toString(16).substring(2, 10)}`,
      username: config.username,
      password: config.password,
      clean: true,
      connectTimeout: 4000,
      reconnectPeriod: 1000,
    };

    try {
      const mqttClient = mqtt.connect(connectUrl, options);
      setClient(mqttClient);
    } catch (error) {
      setStatus("Connection Failed");
      alert(`Initialization Error: ${error.message}`);
    }
  };

  const sendCommand = (action) => {
    if (!client || status !== "Connected Securely") {
      alert("Please establish a connection to your secure cloud cluster first.");
      return;
    }

    if (!targetDevice || !streamTopic) {
      alert("Error: Target Device ID and Stream Topic values cannot be blank.");
      return;
    }

    // Requirement routing formula: prefix/device/action
    const routingTopic = `SENG3030/Wednesday/${config.username}/${targetDevice}/${action}`;

    client.publish(routingTopic, streamTopic, { qos: 1 }, (err) => {
      if (err) {
        alert(`Failed to send command: ${err.message}`);
      } else {
        alert(`Dispatched successfully!\nTopic: ${routingTopic}\nPayload: ${streamTopic}`);
      }
    });
  };

  return (
    <div className="container">
      <h2>SENG3030 - React Prototype Control Panel</h2>

      {/* 1. Network Connection Card */}
      <div className="section">
        <h3>1. Cloud Network Connection</h3>
        <div className="grid">
          <div>
            <label>WebSocket Broker Host:</label>
            <input
              type="text"
              value={config.broker}
              onChange={(e) => setConfig({ ...config, broker: e.target.value })}
            />
          </div>
          <div>
            <label>Secure WS Port:</label>
            <input
              type="number"
              value={config.port}
              onChange={(e) => setConfig({ ...config, port: parseInt(e.target.value) })}
            />
          </div>
          <div>
            <label>My Username Prefix:</label>
            <input
              type="text"
              value={config.username}
              onChange={(e) => setConfig({ ...config, username: e.target.value })}
            />
          </div>
        </div>
        <button
          className="btn-connect"
          onClick={connectMqtt}
          disabled={status === "Connected Securely" || status === "Connecting..."}
        >
          {status === "Connected Securely" ? "✓ System Online" : "Connect React Dashboard"}
        </button>
        <p>Status: <span className="status-text" data-status={status}>{status}</span></p>
      </div>

      {/* 2. Topic Aggregator List Box */}
      <div className="section">
        <h3>2. Network Topic Aggregator (Aggregating SENG3030/#)</h3>

        {/* NEW: Real-time search field */}
        <div style={{ marginBottom: "10px" }}>
          <input
            type="text"
            placeholder="🔍 Search / filter topics in real time..."
            value={searchQuery}
            onChange={(e) => setSearchQuery(e.target.value)}
            style={{ width: "95%", padding: "8px", borderRadius: "4px", border: "1px solid #ccc" }}
          />
        </div>

        <ul id="topicList">
          {filteredTopics.length === 0 ? (
            <li className="placeholder-item">
              {discoveredTopics.length === 0
                ? "Connect to discover active campus streams..."
                : "No matching topics found."}
            </li>
          ) : (
            filteredTopics.map((topic) => (
              <li key={topic} onClick={() => setStreamTopic(topic)}>
                {topic}
              </li>
            ))
          )}
        </ul>
        <p className="hint">💡 Click any discovered stream row to auto-populate routing paths below.</p>
      </div>


      {/* 3. Device Configuration Targeting Command Center */}
      <div className="section">
        <h3>3. Device Routing Command Center</h3>
        <div className="grid grid-uneven">
          <div>
            <label>Target Device ID:</label>
            <input
              type="text"
              value={targetDevice}
              onChange={(e) => setTargetDevice(e.target.value)}
            />
            <span className="hint">e.g., ppatel4567</span>
          </div>
          <div>
            <label>Stream Topic / Payload Configuration Path:</label>
            <input
              type="text"
              placeholder="Select a discovered topic stream above or type a custom path"
              value={streamTopic}
              onChange={(e) => setStreamTopic(e.target.value)}
            />
          </div>
        </div>
        <div className="button-group">
          <button
            className="btn-sub"
            onClick={() => sendCommand("subscribe")}
            disabled={status !== "Connected Securely"}
          >
            ➕ Send SUBSCRIBE Command
          </button>
          <button
            className="btn-unsub"
            onClick={() => sendCommand("unsubscribe")}
            disabled={status !== "Connected Securely"}
          >
            ➖ Send UNSUBSCRIBE Command
          </button>
        </div>
      </div>
    </div>
  );
}
