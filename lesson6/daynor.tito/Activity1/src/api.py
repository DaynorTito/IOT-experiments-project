from flask import Flask, request, jsonify
import requests
from collections import deque

app = Flask(__name__)

EXTERNAL_SOURCE = "https://callback-iot.up.railway.app/data"
NODE_RED_ENDPOINT = "http://localhost:1880/visualize"

data_queue = deque()

def fetch_remote_data():
    response = requests.get(EXTERNAL_SOURCE)
    response.raise_for_status()
    return response.json()

def get_recent_entries(dataset):
    if not dataset or len(dataset) == 0:
        return []
    return dataset[-2:] if len(dataset) >= 2 else dataset

def forward_to_node_red(payload):
    response = requests.post(
        NODE_RED_ENDPOINT,
        headers={"Content-Type": "application/json"},
        json=payload
    )
    response.raise_for_status()
    return response.status_code == 200

@app.route('/data', methods=['GET'])
def retrieve_data():
    try:
        remote_data = fetch_remote_data()
        recent_entries = get_recent_entries(remote_data)

        return jsonify({
            "message": "Data retrieved from external source.",
            "data": recent_entries
        })

    except requests.exceptions.RequestException as e:
        return jsonify({"error": f"External API error: {str(e)}"}), 500
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route('/visualize', methods=['POST'])
def send_to_visualization():
    try:
        incoming_data = request.get_json()

        if not incoming_data:
            return jsonify({"error": "No data provided"}), 400

        payload = incoming_data if isinstance(incoming_data, list) else [incoming_data]

        for entry in payload:
            data_queue.append(entry)

        forward_to_node_red(payload)

        return jsonify({
            "message": "Data forwarded to Node-RED successfully.",
            "records_sent": len(payload)
        })

    except requests.exceptions.RequestException as e:
        return jsonify({"error": f"Node-RED communication error: {str(e)}"}), 500
    except Exception as e:
        return jsonify({"error": str(e)}), 400

@app.route('/new-data', methods=['GET'])
def pop_latest_data():
    try:
        if not data_queue:
            return jsonify({"message": "No data available"}), 404

        latest_entry = data_queue.popleft()

        return jsonify({
            "message": "Last record retrieved and removed from queue.",
            "data": latest_entry
        })

    except Exception as e:
        return jsonify({"error": str(e)}), 500

if __name__ == '__main__':
    app.run(debug=True)
