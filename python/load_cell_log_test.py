import serial
import csv
from datetime import datetime
import time
import re

# Serial port configuration
SERIAL_PORT = 'COM29'
BAUD_RATE = 115200

def parse_weight(line):
    """Extract weight value from the line"""
    match = re.search(r'Current Weight: ([-+]?\d*\.\d+),', line)
    if match:
        return float(match.group(1))
    return None

def main():
    # Open serial port
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    print(f"Connected to {SERIAL_PORT}")
    
    # Create CSV file with timestamp
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    csv_filename = f'load_cell_data_{timestamp}.csv'
    
    with open(csv_filename, 'w', newline='') as csvfile:
        csv_writer = csv.writer(csvfile)
        csv_writer.writerow(['Timestamp', 'Weight (g)'])
        
        try:
            while True:
                if ser.in_waiting:
                    line = ser.readline().decode('utf-8').strip()
                    weight = parse_weight(line)
                    
                    if weight is not None:
                        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
                        csv_writer.writerow([timestamp, weight])
                        print(f"{timestamp}: {weight} g")
                
                time.sleep(0.01)  # Small delay to prevent CPU overuse
                
        except KeyboardInterrupt:
            print("\nLogging stopped by user")
        finally:
            ser.close()
            print(f"Data saved to {csv_filename}")

if __name__ == "__main__":
    main()
