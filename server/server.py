from flask import Flask, render_template, request, jsonify
import socket
import threading
import time

app = Flask(__name__)
client_socket = None

def socket_server():
    global client_socket
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('0.0.0.0', 5555))
    s.listen(5)
    print("✅ Socket server listening on port 5555 (Public access enabled)")

    while True:
        try:
            conn, addr = s.accept()
            print(f"✅ Client connected from {addr}")
            if client_socket:
                try:
                    client_socket.close()
                except:
                    pass
            client_socket = conn

            # Keep connection alive
            while True:
                data = conn.recv(16384)
                if not data:
                    break
        except Exception as e:
            print("Socket error:", e)
            time.sleep(1)

# Start socket server in background
threading.Thread(target=socket_server, daemon=True).start()

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/send_cmd', methods=['POST'])
def send_cmd():
    global client_socket
    if not client_socket:
        return jsonify({'output': '❌ Client not connected. Start the client first!'})

    cmd = request.form.get('command', '').strip()
    if not cmd:
        return jsonify({'output': 'No command entered'})

    try:
        client_socket.sendall((cmd + '\n').encode('utf-8'))
        # Wait for response
        output = client_socket.recv(16384).decode('utf-8', errors='ignore')
        return jsonify({'output': output or '(command executed - no output)'})
    except Exception as e:
        return jsonify({'output': f'❌ Connection error: {str(e)}'})

if __name__ == '__main__':
    print("🚀 Starting Web Server on http://0.0.0.0:5000")
    print("Waiting for C++ client to connect on port 5555...")
    app.run(host='0.0.0.0', port=5000, debug=False)
