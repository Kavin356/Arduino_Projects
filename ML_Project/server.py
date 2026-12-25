from flask import Flask, request, jsonify
import numpy as np
import joblib
import smtplib
from email.mime.text import MIMEText

app = Flask(__name__)

# =========================
# LOAD MODELS
# =========================
scaler = joblib.load("scaler.pkl")
iso = joblib.load("iso.pkl")

# =========================
# EMAIL FUNCTION
# =========================
def send_email_alert(sound, vibration, fault):
    sender_email = "gokulkavin.n@gmail.com"       # 🔴 CHANGE
    receiver_email = "gokulkavin.n@gmail.com"     # 🔴 CHANGE
    password = "Kavin@3506"              # 🔴 CHANGE (APP PASSWORD)

    subject = "🚨 Appliance Fault Detected"
    body = f"""
⚠️ ALERT: Machine Fault Detected

Sound Value: {sound}
Vibration Value: {vibration}
Fault Type: {fault}

Please check the appliance immediately.
"""

    msg = MIMEText(body)
    msg["Subject"] = subject
    msg["From"] = sender_email
    msg["To"] = receiver_email

    try:
        server = smtplib.SMTP("smtp.gmail.com", 587)
        server.starttls()
        server.login(sender_email, password)
        server.sendmail(sender_email, receiver_email, msg.as_string())
        server.quit()
        print("📧 Email Sent!")
    except Exception as e:
        print("❌ Email Error:", e)

# =========================
# STORAGE
# =========================
latest_data = {
    "sound": 0,
    "vibration": 0,
    "status": "No Data",
    "score": 0,
    "fault_type": "None"
}

last_alert_status = "NORMAL"

# =========================
# MAIN LOGIC
# =========================
@app.route('/data', methods=['POST'])
def receive_data():
    global latest_data, last_alert_status

    data = request.json
    sound = data.get('sound', 0)
    vibration = data.get('vibration', 0)

    # Feature vector
    features = np.array([sound, vibration])
    features = np.pad(features, (0, 43 - len(features)))
    features = features.reshape(1, -1)

    features_scaled = scaler.transform(features)

    score = iso.decision_function(features_scaled)[0]

    # =========================
    # 🔥 UPDATED SENSITIVE LOGIC
    # =========================
    if score < 0 or vibration > 600 or (sound > 400 and vibration > 500):
        status = "FAULT"

        if vibration > 800:
            fault = "Bearing Fault"
        elif vibration > 600:
            fault = "Severe Vibration Fault"
        elif sound > 400:
            fault = "Imbalance Fault"
        else:
            fault = "General Fault"

    else:
        status = "NORMAL"
        fault = "None"

    # =========================
    # EMAIL ALERT (ONLY ON CHANGE)
    # =========================
    if status == "FAULT" and last_alert_status != "FAULT":
        send_email_alert(sound, vibration, fault)

    last_alert_status = status

    # =========================
    # SAVE DATA
    # =========================
    latest_data = {
        "sound": sound,
        "vibration": vibration,
        "status": status,
        "score": float(score),
        "fault_type": fault
    }

    return jsonify(latest_data)

# =========================
# GET RESULT
# =========================
@app.route('/get_result', methods=['GET'])
def get_result():
    return jsonify(latest_data)

# =========================
# RUN SERVER
# =========================
if __name__ == '__main__':
    print("🚀 Server Running (Enhanced Detection)...")
    app.run(host='0.0.0.0', port=5000)