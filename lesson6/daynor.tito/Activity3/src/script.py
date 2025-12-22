import requests
import struct
import sys
from datetime import datetime

API_URL = "https://callback-iot.up.railway.app/data"

def fetch_api_data():
    """Obtiene los datos del endpoint externo."""
    response = requests.get(API_URL)
    response.raise_for_status()
    return response.json()

def parse_hex_record(hex_str):
    """Decodifica un string hexadecimal en temperatura, humedad y presión."""
    raw_bytes = bytes.fromhex(hex_str)
    temperature = struct.unpack('<f', raw_bytes[0:4])[0]
    humidity = struct.unpack('<f', raw_bytes[4:8])[0]
    pressure = struct.unpack('<f', raw_bytes[8:12])[0]
    return temperature, humidity, pressure

def format_iso_timestamp(iso_str):
    """Convierte timestamp ISO a formato legible YYYY-MM-DD HH:MM:SS."""
    dt = datetime.fromisoformat(iso_str.replace('Z', '+00:00'))
    return dt.strftime('%Y-%m-%d %H:%M:%S')

def format_value(value):
    """Redondea un float a 4 decimales y elimina ceros innecesarios."""
    formatted = f"{value:.4f}"
    return formatted.rstrip('0').rstrip('.')

def validate_num_records(arg):
    """Valida que el argumento de número de registros sea un entero positivo."""
    try:
        num = int(arg)
        if num <= 0:
            raise ValueError("Number of records must be positive")
        return num
    except ValueError as e:
        print(f"Invalid number: {e}")
        sys.exit(1)

def process_records(records, count):
    """Procesa los registros con 'hexData' y los imprime formateados."""
    hex_records = [r for r in records if 'hexData' in r]
    if not hex_records:
        print("No records with hexData found")
        return

    to_process = hex_records[:count]
    print(f"Processing {len(to_process)} records with hexData:")
    print("=" * 40)

    for rec in to_process:
        device = rec.get('device', 'Unknown')
        timestamp = format_iso_timestamp(rec.get('timestamp', ''))
        hex_data = rec['hexData']
        temperature, humidity, pressure = parse_hex_record(hex_data)

        print(f"Device:      {device}")
        print(f"Date:        {timestamp}")
        print(f"HexData:     {hex_data}")
        print(f"Temperature: {format_value(temperature)} °C")
        print(f"Humidity:    {format_value(humidity)} %")
        print(f"Pressure:    {format_value(pressure)} hPa")
        print("=" * 40)

def main():
    if len(sys.argv) != 2:
        print("Usage: python script.py <number_of_records>")
        sys.exit(1)

    num_records = validate_num_records(sys.argv[1])

    try:
        data = fetch_api_data()
        process_records(data, num_records)

    except requests.exceptions.RequestException as e:
        print(f"API request error: {e}")
    except Exception as e:
        print(f"Unexpected error: {e}")

if __name__ == "__main__":
    main()
