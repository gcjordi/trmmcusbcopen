import time
import serial

PORT = "/dev/ttyACM0"
BAUD = 115200

def main():
    ser = serial.Serial(PORT, BAUD, timeout=0.2)
    time.sleep(1.0)

    u = 0.0
    print("Envia u al MCU. Ctrl+C per sortir.")
    while True:
        # exemple: rampa suau
        u += 0.05
        if u > 1.0: u = -1.0

        ser.write(f"{u}\n".encode())

        # llegeix línies de retorn
        line = ser.readline().decode(errors="ignore").strip()
        if line:
            print(line)

        time.sleep(0.2)

if __name__ == "__main__":
    main()
