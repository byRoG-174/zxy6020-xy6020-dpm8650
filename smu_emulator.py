import socket
import sys
import time
import random

# Конфигурация сервера
HOST = '127.0.0.1'  # Локальный адрес (localhost)
PORT = 8888         # Порт, который указан в коде ESP32

# Начальные уставки блока питания (эмулируем XY6020)
target_voltage = 12.0
max_current = 5.0
output_on = False

print("--- SCPI PPS PSU Network Emulator Starting ---")
print(f"[INFO] Server will listen on {HOST}:{PORT}")

# Создаем TCP сокет
server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)

try:
    server_socket.bind((HOST, PORT))
    server_socket.listen(1)
except Exception as e:
    print(f"[ERROR] Failed to bind to port {PORT}: {e}")
    sys.exit(1)

print("[INFO] Waiting for SmuView connection...")
while True:
    client_socket, client_address = server_socket.accept()
    print(f"\n[BRIDGE] SmuView connected from {client_address}")
    client_socket.settimeout(5.0)
    
    buffer = ""
    try:
        while True:
            data = client_socket.recv(1024)
            if not data:
                print("[BRIDGE] SmuView disconnected.")
                break
                
            buffer += data.decode('utf-8', errors='ignore')
            
            # Обрабатываем команды, разделенные переносом строки
            while "\n" in buffer:
                line, buffer = buffer.split("\n", 1)
                command = line.replace("\r", "").strip()
                
                if not command:
                    continue
                
                cmd_upper = command.upper()
                print(f"[SCPI IN]  {command}")
                
                # =================================================================
                # 1. Идентификация и Обязательный Статус Rigol DP811 (1 канал, до 20А)
                # =================================================================
                if cmd_upper in ["*IDN?", "IDN?"]:
                    resp = "Rigol Technologies,DP811,DP8A000000000,01.14\n"
                    print(f"[SCPI OUT] {resp.strip()}")
                    client_socket.sendall(resp.encode('utf-8'))
                    
                elif cmd_upper in ["*OPC?", "OPC?"]:
                    client_socket.sendall(b"1\n")
                elif cmd_upper in ["*STB?", "STB?"]:
                    client_socket.sendall(b"0\n")
                elif cmd_upper in ["*ESR?", "ESR?"]:
                    client_socket.sendall(b"0\n")
                elif cmd_upper in ["*CLS", "CLS"]:
                    pass
                elif "SYST:LOC" in cmd_upper or "SYSTEM:LOCAL" in cmd_upper:
                    print("[SCPI OUT] OK (System Local)")
                elif "SYST:REM" in cmd_upper or "SYSTEM:REMOTE" in cmd_upper:
                    print("[SCPI OUT] OK (System Remote)")

                # =================================================================
                # 2. Обязательные Системные Настройки Rigol
                # =================================================================
                elif "SYST:BEEP:STAT?" in cmd_upper or "SYSTEM:BEEP:STATE?" in cmd_upper:
                    client_socket.sendall(b"OFF\n")
                elif "SYST:LOCK?" in cmd_upper or "SYSTEM:LOCK?" in cmd_upper:
                    client_socket.sendall(b"OFF\n")

                # =================================================================
                # 3. Метрология (Чтение фактических значений с шумом)
                # =================================================================
                elif "MEAS:VOLT" in cmd_upper or "MEASURE:VOLTAGE" in cmd_upper or cmd_upper.endswith("VOLT?"):
                    if output_on:
                        noise = random.uniform(-0.02, 0.02)
                        current_v = max(0.0, target_voltage + noise)
                    else:
                        current_v = 0.0
                    resp = f"{current_v:.4f}\n"
                    client_socket.sendall(resp.encode('utf-8'))
                    
                elif "MEAS:CURR" in cmd_upper or "MEASURE:CURRENT" in cmd_upper or cmd_upper.endswith("CURR?"):
                    if output_on:
                        noise = random.uniform(-0.005, 0.005)
                        current_i = max(0.0, (target_voltage / 10.0) + noise)
                    else:
                        current_i = 0.0
                    resp = f"{current_i:.4f}\n"
                    client_socket.sendall(resp.encode('utf-8'))

                # =================================================================
                # 4. Чтение настроенных уставок (Синхронизация ползунков)
                # =================================================================
                elif "SOUR:VOLT?" in cmd_upper or "SOURCE:VOLTAGE?" in cmd_upper:
                    resp = f"{target_voltage:.4f}\n"
                    client_socket.sendall(resp.encode('utf-8'))
                    
                elif "SOUR:CURR?" in cmd_upper or "SOURCE:CURRENT?" in cmd_upper:
                    resp = f"{max_current:.4f}\n"
                    client_socket.sendall(resp.encode('utf-8'))

                # =================================================================
                # 5. Установка значений (Напряжение и Ток)
                # =================================================================
                elif cmd_upper.startswith("VOLT ") or "VOLTAGE " in cmd_upper:
                    try:
                        target_voltage = float(command.split()[-1])
                        print(f"[PSU STATE] Voltage updated to: {target_voltage}V")
                    except:
                        pass
                    
                elif cmd_upper.startswith("CURR ") or "CURRENT " in cmd_upper:
                    try:
                        max_current = float(command.split()[-1])
                        print(f"[PSU STATE] Current limit updated to: {max_current}A")
                    except:
                        pass

                # =================================================================
                # 6. Управление выходом (Вкл / Выкл)
                # =================================================================
                elif "OUTP ON" in cmd_upper or "OUTPUT ON" in cmd_upper or "OUTP 1" in cmd_upper:
                    output_on = True
                    print("[PSU STATE] Output ENABLED")
                    
                elif "OUTP OFF" in cmd_upper or "OUTPUT OFF" in cmd_upper or "OUTP 0" in cmd_upper:
                    output_on = False
                    print("[PSU STATE] Output DISABLED")
                    
                elif "OUTP?" in cmd_upper or "OUTPUT?" in cmd_upper:
                    resp = "1\n" if output_on else "0\n"
                    client_socket.sendall(resp.encode('utf-8'))

                # Общая ловушка для непредусмотренных команд (выдаем пустой перевод строки)
                else:
                    client_socket.sendall(b"\n")
                    
    except Exception as e:
        print(f"[ERROR] Connection dropped: {e}")
    finally:
        client_socket.close()
