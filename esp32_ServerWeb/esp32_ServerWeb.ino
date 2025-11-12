#include <WiFi.h>
#include <WebServer.h>

// =========================
// 🔧 CONFIGURACIÓN WiFi
// =========================
const char* ssid = "TU_SSID";       // 🔸 Cambia por el nombre de tu red
const char* password = "TU_PASSWORD"; // 🔸 Cambia por tu contraseña

// =========================
// 🌐 Servidor
// =========================
WebServer server(80);

// =========================
// 🅿️ Estado de los 8 parqueos
// =========================
bool spots[9] = {false,false,false,false,false,false,false,false,false};

// =========================
// 🧱 Página HTML (Dashboard Hotpark)
// =========================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>Hotpark Dashboard</title>
<style>
  body {
    font-family: 'Poppins', sans-serif;
    background: linear-gradient(180deg, #f9f9f9, #eaeaea);
    color: #222;
    display: flex;
    flex-direction: column;
    align-items: center;
    min-height: 100vh;
    margin: 0;
  }
  h1 {
    font-size: 2.5em;
    margin-top: 30px;
    background: linear-gradient(90deg, #ff3c00, #ff9a00);
    -webkit-background-clip: text;
    -webkit-text-fill-color: transparent;
  }
  .status-board {
    margin-top: 20px;
    background: #fff;
    border-radius: 20px;
    padding: 25px 40px;
    box-shadow: 0 0 15px rgba(0, 0, 0, 0.1);
    text-align: center;
  }
  .status {
    font-size: 1.3em;
    margin-bottom: 15px;
  }
  .parking-grid {
    display: grid;
    grid-template-columns: repeat(4, 110px);
    gap: 20px;
    margin-top: 20px;
    justify-content: center;
  }
  .spot {
    width: 110px;
    height: 110px;
    display: flex;
    flex-direction: column;
    justify-content: center;
    align-items: center;
    border: 3px solid #ccc;
    border-radius: 15px;
    text-align: center;
    font-size: 1.6em;
    background: #fdfdfd;
    transition: 0.3s;
    cursor: pointer;
  }
  .spot.available {
    border-color: #44c767;
    box-shadow: 0 0 10px rgba(68, 199, 103, 0.3);
  }
  .spot.occupied {
    border-color: #ff4747;
    box-shadow: 0 0 10px rgba(255, 71, 71, 0.3);
  }
  .spot small {
    display: block;
    font-size: 0.8em;
    color: #444;
    margin-top: 5px;
  }
  button {
    margin-top: 25px;
    background: linear-gradient(90deg, #ff4a00, #ffb300);
    border: none;
    color: white;
    padding: 10px 25px;
    border-radius: 12px;
    font-size: 1em;
    cursor: pointer;
  }
</style>
</head>
<body>
  <h1>🔥 Hotpark Dashboard 🔥</h1>

  <div class="status-board">
    <div class="status">
      🚗 Ocupados: <span id="ocupados">0</span> &nbsp; | &nbsp; 🅿️ Disponibles: <span id="disponibles">8</span>
    </div>

    <div class="parking-grid" id="parkingGrid"></div>
  </div>

  <script>
    const totalSpots = 8;
    const grid = document.getElementById("parkingGrid");
    const spots = [];

    function crearSpots() {
      for (let i = 1; i <= totalSpots; i++) {
        const div = document.createElement("div");
        div.classList.add("spot", "available");
        div.innerHTML = `🅿️<small>Espacio ${i}</small>`;
        div.onclick = () => toggleSpot(i);
        grid.appendChild(div);
        spots[i] = div;
      }
      actualizarContadores();
    }

    function setSpotState(id, ocupado) {
      const div = spots[id];
      if (!div) return;
      div.classList.toggle("available", !ocupado);
      div.classList.toggle("occupied", ocupado);
      div.innerHTML = ocupado
        ? `🚗<small>Ocupado</small>`
        : `🅿️<small>Espacio ${id}</small>`;
      actualizarContadores();
    }

    function actualizarContadores() {
      const ocupados = document.querySelectorAll(".occupied").length;
      document.getElementById("ocupados").textContent = ocupados;
      document.getElementById("disponibles").textContent = totalSpots - ocupados;
    }

    // --- Leer estado desde el ESP32 ---
    async function getStatusFromESP() {
      try {
        const res = await fetch("/status");
        const data = await res.json();
        for (let id in data) setSpotState(Number(id), data[id]);
      } catch (e) {
        console.log("Error al obtener datos del ESP32:", e);
      }
    }

    // --- Cambiar estado manualmente ---
    async function toggleSpot(id) {
      const div = spots[id];
      const ocupado = div.classList.contains("available");
      setSpotState(id, ocupado);
      await fetch(`/update?spot=${id}&state=${ocupado ? 1 : 0}`);
    }

    crearSpots();
    setInterval(getStatusFromESP, 3000);
    getStatusFromESP();
  </script>
</body>
</html>
)rawliteral";

// =========================
// 🧩 Funciones del servidor
// =========================

// Página principal
void handleRoot() {
  server.send_P(200, "text/html", index_html);
}

// Retorna el estado de los parqueos en formato JSON
void handleStatus() {
  String json = "{";
  for (int i = 1; i <= 8; i++) {
    json += "\"" + String(i) + "\":" + (spots[i] ? "true" : "false");
    if (i < 8) json += ",";
  }
  json += "}";
  server.send(200, "application/json", json);
}

// Actualiza el estado de un parqueo específico (GET: /update?spot=3&state=1)
void handleUpdate() {
  if (server.hasArg("spot") && server.hasArg("state")) {
    int spot = server.arg("spot").toInt();
    bool state = server.arg("state").toInt();
    if (spot >= 1 && spot <= 8) {
      spots[spot] = state;
      Serial.printf("Espacio %d -> %s\n", spot, state ? "OCUPADO" : "LIBRE");
    }
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.begin(ssid, password);
  Serial.printf("Conectando a %s", ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Conectado a WiFi");
  Serial.print("🌐 IP del ESP32: ");
  Serial.println(WiFi.localIP());

  // Rutas
  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/update", handleUpdate);

  server.begin();
  Serial.println("🚀 Servidor iniciado.");
}

void loop() {
  server.handleClient();
}
