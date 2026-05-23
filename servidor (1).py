# ============================================================
#   SERVIDOR PUENTE — Arduino → WebSocket → Página Web
# ============================================================

import serial
import json
import threading
from flask import Flask
from flask_socketio import SocketIO

# ── Configuración ──────────────────────────────
PUERTO_ARDUINO = 'COM4' # Cambia esto según el puerto en tu PC
BAUD_RATE = 9600
HOST = '0.0.0.0'
PORT = 3000

# ── Flask + SocketIO ───────────────────────────
app = Flask(__name__)
app.config['SECRET_KEY'] = 'biodigestor2026'
sio = SocketIO(app, cors_allowed_origins='*')

# ───────────────────────────────────────────────
def leer_arduino():
    try:
        ser = serial.Serial(PUERTO_ARDUINO, BAUD_RATE, timeout=2)
        print(f"[OK] Arduino conectado en {PUERTO_ARDUINO}")
    except Exception as e:
        print(f"[ERROR] No se pudo abrir {PUERTO_ARDUINO}: {e}")
        return

    while True:
        try:
            linea = ser.readline().decode('utf-8').strip()
            if linea.startswith('{'):
                datos = json.loads(linea)
                sio.emit('sensores', datos)
                print(f"[DATO] {datos}")
        except json.JSONDecodeError:
            pass
        except Exception as e:
            print(f"[ERROR] {e}")

# ───────────────────────────────────────────────
@app.route('/')
def index():
    return '<h2>Servidor Biodigestor funcionando</h2>'

# ───────────────────────────────────────────────
if __name__ == '__main__':
    hilo = threading.Thread(
        target=leer_arduino,
        daemon=True
    )
    hilo.start()
    
    print(f"[INFO] Servidor iniciado en http://localhost:{PORT}")
    sio.run(app, host=HOST, port=PORT)