//===IMPORTS===\\
import React, { useState, useEffect } from "react";
import mqtt from "mqtt";
import "./App.css";

//===MQTT CONNECTION SETTINGS===\\
const DEFAULT_CONFIG = {
  broker: "p07da41d.ala.us-east-1.emqxsl.com",
  port: 8084, // Secure WebSockets port for your EMQX Cloud cluster
  username: "ogingerich5354",
  password: "5354",
};

export default function App() {
  //===USE STATES===\\
  const [config, setConfig] = useState(DEFAULT_CONFIG);
  const [targetDevice, setTargetDevice] = useState("apalmer2583");
  const [streamTopic, setStreamTopic] = useState("");
  const [client, setClient] = useState(null);
  const [status, setStatus] = useState("Disconnected");
  const [discoveredTopics, setDiscoveredTopics] = useState([]);
  const [searchQuery, setSearchQuery] = useState("");
  const [commandStatus, setCommandStatus] = useState({ text: "", isSuccess: true });


  //==SEARCHABLE ENDPOINT===\\
  const filteredTopics = discoveredTopics.filter((topic) =>
    topic.toLowerCase().includes(searchQuery.toLowerCase()) //Filters discovered/available endpoints based on the search box
  );

  //===CREATE MQTT CLIENT===\\
  useEffect(() => {
    if (!client) return;

    console.log("MQTT Client instance initialized. Registering event listeners...", client);

    client.on("connect", () => {
      console.log("SUCCESS: Connected to MQTT Broker");
      setStatus("Connected");
      client.subscribe("SENG3030/#", (err) => {             //Error handling
        if (err) console.error("Subscription error:", err); //Log error to console if one occurs
        else console.log("Successfully subscribed to discovery topic: SENG3030/#");
      });
    });

    //===UPDATE DISCOVERED ENDPOINTS===\\
    client.on("message", (topic, message) => {
      console.log(`Received incoming network stream from topic: ${topic}`);
      setDiscoveredTopics((prev) => {
        if (prev.includes(topic)) {
          return prev;  //Do nothing if topic is already in the list
        }
        else {
          const updatedList = [...prev, topic]; //Update list if the topic is new
          return updatedList.sort();
        }
      });
    });

    //===ERROR/STATUS HANDLING===\\
    client.on("error", (err) => {
      console.error("MQTT Client Socket Error:", err);
      setStatus("Connection Failed");
    });

    client.on("close", () => {
      console.warn("MQTT Connection closed by broker.");
      setStatus("Disconnected");
    });

    client.on("reconnect", () => {
      console.log("Attempting to reconnect to broker...");
      setStatus("Connecting...");
    });

    return () => {
      client.end();
    };
  }, [client]);

  //===CONNECT TO MQTT===\\
  const connectMqtt = () => {
    setStatus("Connecting...");

    const connectUrl = `wss://${config.broker}:${config.port}/mqtt`;  //WebSocket target path URL

    //===CONNECTION OPTIONS===\\
    const options = {
      clientId: `react_control_panel_${Math.random().toString(16).substring(2, 10)}`, //Create random client ID
      username: config.username,
      password: config.password,
      clean: true,
      connectTimeout: 4000,
      reconnectPeriod: 1000,
    };

    //Connect to MQTT and handle any connection error(s)
    try {
      const mqttClient = mqtt.connect(connectUrl, options);
      setClient(mqttClient);
    } catch (error) {
      setStatus("Connection Failed");
      alert(`Initialization Error: ${error.message}`);
    }
  };

  //===SEND COMMANDS===\\
  const sendCommand = (action) => {
    console.log(`UI Action: Triggered sendCommand for action: ${action}`);

    if (!client) {
      setCommandStatus({ text: "Error: Client not connected to broker.", isSuccess: false });
      return;
    }
    
    //If any of the required fields are empty
    if (!targetDevice || !streamTopic) {
      setCommandStatus({ text: "Error: Fields cannot be blank.", isSuccess: false });
      return;
    }

    const routingTopic = `SENG3030/Wednesday/${config.username}/${targetDevice}/${action}`; //Create the topic

    try {
      client.publish(routingTopic, streamTopic, { qos: 0, retain: false }, (err) => {
        if (err) {  //Handle error on sending message
          setCommandStatus({ text: `Failed: ${err.message}`, isSuccess: false });
        } else {  //Command sent successfully
          setCommandStatus({
            text: `Success: Sent ${action.toUpperCase()} command for ${targetDevice}`,
            isSuccess: true
          });

          //Clears status message after 5 seconds
          setTimeout(() => {
            setCommandStatus({ text: "", isSuccess: true });
          }, 5000);
        }
      });
    } catch (error) { //Error handling
      setCommandStatus({ text: `Exception caught: ${error.message}`, isSuccess: false });
    }
  };

  //===HTML ELEMENTS===\\
  return (
    <div className="container">
      <h2>SENG3030 CONTROL PANEL</h2>

      {/*Network Connection*/}
      <div className="section">
        <h3>Connection Options</h3>
        <div className="grid">
          <div>
            <label>MQTT Host:</label>
            <input
              type="text"
              value={config.broker}
              onChange={(e) => setConfig({ ...config, broker: e.target.value })}
            />
          </div>
          <div>
            <label>Port:</label>
            <input
              type="number"
              value={config.port}
              onChange={(e) => setConfig({ ...config, port: parseInt(e.target.value) })}
            />
          </div>
          <div>
            <label>Username:</label>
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
          disabled={status === "Connected" || status === "Connecting..."}
        >
          {status === "Connected" ? "System Online" : "Connect"}
        </button>
        <p>Status: <span className="status-text" data-status={status}>{status}</span></p>
      </div>

      {/*Topic List*/}
      <div className="section">
        <h3>AVAILABLE TOPIC LIST (All topics under SENG3030/#)</h3>

        {/*Search box for topic list*/}
        <div style={{ marginBottom: "10px" }}>
          <input
            type="text"
            placeholder="Search / filter topics..."
            value={searchQuery}
            onChange={(e) => setSearchQuery(e.target.value)}
            style={{ width: "95%", padding: "8px", borderRadius: "4px", border: "1px solid #ccc" }}
          />
        </div>

        <ul id="topicList">
          {filteredTopics.length === 0 ? (
            <li className="placeholder-item">
              {discoveredTopics.length === 0
                ? "Connect to see abailable topics..."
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
        <p className="hint">Click any row to auto-populate command destination.</p>
      </div>


      {/*Command Area*/}
      <div className="section">
        <h3>Command / Message</h3>
        <div className="grid grid-uneven">
          <div>
            <label>Target Device ID:</label>
            <input
              type="text"
              value={targetDevice}
              onChange={(e) => setTargetDevice(e.target.value)}
            />
            <span className="hint">e.g., apalmer2583</span>
          </div>
          <div>
            <label>Topic to Subscribe / Unsubscribe from:</label>
            <input
              type="text"
              placeholder="Select an available topic above or type a custom path"
              value={streamTopic}
              onChange={(e) => setStreamTopic(e.target.value)}
            />
          </div>
        </div>
        <div className="button-group">
          <button
            className="btn-sub"
            onClick={() => sendCommand("subscribe")}
            disabled={status !== "Connected"}
          >
            Send SUBSCRIBE Command
          </button>
          <button
            className="btn-unsub"
            onClick={() => sendCommand("unsubscribe")}
            disabled={status !== "Connected"}
          >
            Send UNSUBSCRIBE Command
          </button>
        </div>

        {/*Status Message*/}
        {commandStatus.text && (
          <div
            style={{
              marginTop: "12px",
              padding: "10px",
              borderRadius: "4px",
              fontWeight: "bold",
              fontSize: "0.9rem",
              backgroundColor: commandStatus.isSuccess ? "#d4edda" : "#f8d7da",
              color: commandStatus.isSuccess ? "#155724" : "#721c24",
              border: `1px solid ${commandStatus.isSuccess ? "#c3e6cb" : "#f5c6cb"}`
            }}
          >
            {commandStatus.text}
          </div>
        )}

      </div>
    </div>
  );
}
