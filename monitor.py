import psutil
import GPUtil
import socket
import time

# Byt ut mot IP-adressen som visades på din OLED-skärm
ESP32_IP = "192.168.0.197" 
UDP_PORT = 4210

# Skapa en UDP-socket
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

print(f"Skickar nätverksdata till {ESP32_IP}:{UDP_PORT}...")
print("Tryck Ctrl+C för att avbryta.")

while True:
    try:
        # Läs av sensorer
        cpu_usage = psutil.cpu_percent()
        gpus = GPUtil.getGPUs()
        gpu_usage = int(gpus[0].temperature) if gpus else 0
        
        # Formatera datan
        data_string = f"C:{int(cpu_usage)},G:{int(gpu_usage)}"
        
        # Skicka över Wi-Fi
        print("Skickar:", data_string)
        sock.sendto(data_string.encode('utf-8'), (ESP32_IP, UDP_PORT))
        
        # Uppdateringsfrekvens
        time.sleep(1) 
        
    except KeyboardInterrupt:
        print("\nAvslutar...")
        break
    except Exception as e:
        print(f"Ett nätverksfel uppstod: {e}")
        time.sleep(2)