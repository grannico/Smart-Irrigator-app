// UUID standard del servizio UART BLE (es. per HM-10 o moduli similari)
const BLE_SERVICE_UUID = '0000ffe0-0000-1000-8000-00805f9b34fb';
const BLE_CHARACTERISTIC_UUID = '0000ffe1-0000-1000-8000-00805f9b34fb';

const connectBtn = document.getElementById('connectBtn');
const statusText = document.getElementById('statusText');
const soilMoistureEl = document.getElementById('soilMoisture');
const temperatureEl = document.getElementById('temperature');
const aiDecisionEl = document.getElementById('aiDecision');
const eventHistoryEl = document.getElementById('eventHistory');

let bluetoothDevice;
let characteristic;

connectBtn.addEventListener('click', async () => {
    if (bluetoothDevice && bluetoothDevice.gatt.connected) {
        bluetoothDevice.gatt.disconnect();
        return;
    }

    try {
        statusText.textContent = "Ricerca dispositivi...";
        statusText.className = "status disconnected";
        
        // Richiesta dispositivo Bluetooth
        bluetoothDevice = await navigator.bluetooth.requestDevice({
            filters: [{ services: [BLE_SERVICE_UUID] }]
        });

        bluetoothDevice.addEventListener('gattserverdisconnected', onDisconnected);

        statusText.textContent = "Connessione in corso...";
        
        const server = await bluetoothDevice.gatt.connect();
        const service = await server.getPrimaryService(BLE_SERVICE_UUID);
        characteristic = await service.getCharacteristic(BLE_CHARACTERISTIC_UUID);
        
        await characteristic.startNotifications();
        characteristic.addEventListener('characteristicvaluechanged', handleData);
        
        statusText.textContent = `Connesso: ${bluetoothDevice.name || 'STM32'}`;
        statusText.className = "status connected";
        connectBtn.textContent = "Disconnetti";
        connectBtn.style.background = "var(--danger)";
        
        addHistoryEvent("Sistema Connesso");

    } catch (error) {
        console.error("Errore BLE:", error);
        statusText.textContent = `Errore: ${error.message}`;
        statusText.className = "status disconnected";
    }
});

function onDisconnected() {
    statusText.textContent = "Disconnesso";
    statusText.className = "status disconnected";
    connectBtn.textContent = "Connetti STM32";
    connectBtn.style.background = "var(--primary)";
    addHistoryEvent("Sistema Disconnesso");
}

let buffer = "";

function handleData(event) {
    const value = new TextDecoder().decode(event.target.value);
    buffer += value;
    
    // Controlla se c'è un pacchetto completo terminato da \n
    if (buffer.includes('\n')) {
        const packets = buffer.split('\n');
        // Mantieni l'ultimo pezzo se incompleto
        buffer = packets.pop();
        
        packets.forEach(packet => {
            if (packet.trim()) {
                parsePacket(packet.trim());
            }
        });
    }
}

function parsePacket(jsonString) {
    try {
        // Il firmware C++ invia un simil-JSON: {"status":"IRRIGATE","sm":35.5,"t":26.1}
        const data = JSON.parse(jsonString);
        
        if(data.sm) soilMoistureEl.textContent = `${data.sm}%`;
        if(data.t) temperatureEl.textContent = `${data.t}°C`;
        
        if (data.status) {
            if (data.status.includes("DO NOT")) {
                aiDecisionEl.textContent = "IRRIGAZIONE SOSPESA";
                aiDecisionEl.className = "decision-indicator do-not-irrigate";
                addHistoryEvent("Decisione: OFF", "off");
            } else {
                aiDecisionEl.textContent = "IRRIGAZIONE IN CORSO";
                aiDecisionEl.className = "decision-indicator irrigate";
                addHistoryEvent("Decisione: ON", "on");
            }
        }
    } catch (e) {
        console.warn("Dati non JSON ricevuti:", jsonString);
        // Fallback log
        addHistoryEvent(`Raw: ${jsonString}`);
    }
}

function addHistoryEvent(message, type = "neutral") {
    const li = document.createElement('li');
    li.className = 'history-item';
    
    const time = new Date().toLocaleTimeString([], {hour: '2-digit', minute:'2-digit', second:'2-digit'});
    
    let colorStyle = "";
    if (type === "on") colorStyle = "color: var(--primary)";
    else if (type === "off") colorStyle = "color: var(--danger)";
    
    li.innerHTML = `
        <span style="${colorStyle}">${message}</span>
        <span class="time">${time}</span>
    `;
    
    eventHistoryEl.prepend(li);
    
    // Mantieni solo gli ultimi 20 eventi
    if (eventHistoryEl.children.length > 20) {
        eventHistoryEl.removeChild(eventHistoryEl.lastChild);
    }
}

// ==========================================
// MODALITÀ SIMULATORE (Test senza Hardware)
// ==========================================
const simulateBtn = document.getElementById('simulateBtn');
if (simulateBtn) {
    simulateBtn.addEventListener('click', () => {
        // Genera valori finti casuali
        const fakeMoisture = (Math.random() * (800 - 400) + 400).toFixed(1); // Tra 400 e 800
        const fakeTemp = (Math.random() * (35 - 15) + 15).toFixed(1);        // Tra 15 e 35
        
        // Simula la logica dell'AI (sopra 600 irriga, sotto no)
        const fakeStatus = fakeMoisture > 600 ? "IRRIGATE" : "DO NOT IRRIGATE";
        
        // Costruisci la stringa JSON identica a quella che manda la STM32
        const fakeJsonString = JSON.stringify({
            status: fakeStatus,
            sm: parseFloat(fakeMoisture),
            t: parseFloat(fakeTemp)
        });
        console.log("Simulazione ricezione BLE:", fakeJsonString);
        // Se l'app ha cambiato l'interfaccia, forzala a sembrare connessa
        document.getElementById('statusText').textContent = "Connesso (Modalità Simulatore)";
        document.getElementById('statusText').className = "status connected";
        // Passa i dati finti alla tua funzione originale come se arrivassero dal Bluetooth
        parsePacket(fakeJsonString);
    });
}
