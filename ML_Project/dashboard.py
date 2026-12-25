import streamlit as st
import requests
import time
import pandas as pd

# For alert sound (Windows only)
try:
    import winsound
except:
    winsound = None

st.set_page_config(page_title="Smart Appliance Monitoring", layout="wide")

st.title("🔧 Smart Appliance Failure Detection System")

# =========================
# APPLIANCE DETECTION LOGIC
# =========================
def detect_appliance(sound, vibration):
    if vibration > 700:
        return "Water Pump / Motor"
    elif sound > 400:
        return "Washing Machine"
    else:
        return "Fan"

# =========================
# MANUAL INPUT
# =========================
st.subheader("🧪 Manual Test Input")

col1, col2, col3 = st.columns(3)

sound_input = col1.number_input("🔊 Sound Value", value=100)
vibration_input = col2.number_input("📳 Vibration Value", value=100)

manual_result = None
appliance_manual = detect_appliance(sound_input, vibration_input)

if col3.button("🚀 Test Input"):
    try:
        res = requests.post(
            "http://localhost:5000/data",
            json={"sound": sound_input, "vibration": vibration_input}
        )
        manual_result = res.json()
    except:
        st.error("❌ Server not reachable")

# =========================
# SHOW MANUAL RESULT
# =========================
if manual_result:
    st.subheader("🔍 Manual Test Result")

    if manual_result["status"] == "FAULT":
        st.error(f"🚨 FAULT DETECTED - {manual_result['fault_type']}")

        st.markdown("""
        <div style='background-color:#ff4b4b;padding:15px;border-radius:10px;color:white;font-size:20px;text-align:center'>
        🚨 ALERT! MACHINE FAILURE DETECTED 🚨
        </div>
        """, unsafe_allow_html=True)

        if winsound:
            winsound.Beep(1500, 700)

    else:
        st.success("✅ NORMAL")

    st.write("📊 Score:", round(manual_result["score"], 3))
    st.write("🧺 Appliance:", appliance_manual)

# =========================
# LIVE MONITORING
# =========================
st.subheader("📡 Live Monitoring")

status_box = st.empty()
chart_box = st.empty()

if "history" not in st.session_state:
    st.session_state.history = []

while True:
    try:
        res = requests.get("http://localhost:5000/get_result")
        data = res.json()

        status = data.get("status", "No Data")
        score = data.get("score", 0)
        fault = data.get("fault_type", "N/A")

        sound_live = data.get("sound", 0)
        vibration_live = data.get("vibration", 0)

        appliance_live = detect_appliance(sound_live, vibration_live)

        # Save history
        st.session_state.history.append(score)
        if len(st.session_state.history) > 20:
            st.session_state.history.pop(0)

        # =========================
        # DISPLAY CARDS
        # =========================
        with status_box.container():
            col1, col2, col3, col4 = st.columns(4)

            # STATUS
            if status == "FAULT":
                col1.markdown("### 🚨 Status")
                col1.error("FAULT DETECTED")

                st.markdown("""
                <div style='background-color:#ff0000;padding:15px;border-radius:10px;color:white;font-size:18px;text-align:center'>
                ⚠️ CRITICAL ALERT ⚠️
                </div>
                """, unsafe_allow_html=True)

                if winsound:
                    winsound.Beep(1200, 500)

            else:
                col1.markdown("### ✅ Status")
                col1.success("NORMAL")

            # SCORE
            col2.markdown("### 📊 Score")
            col2.metric("Anomaly Score", round(score, 3))

            # FAULT TYPE
            col3.markdown("### ⚙ Fault Type")
            col3.info(fault)

            # APPLIANCE
            col4.markdown("### 🧺 Appliance")
            col4.success(appliance_live)

        # =========================
        # GRAPH
        # =========================
        with chart_box.container():
            st.subheader("📈 Live Score Trend")

            df = pd.DataFrame(st.session_state.history, columns=["Score"])
            st.line_chart(df)

        time.sleep(2)

    except:
        st.warning("⚠ Waiting for data from ESP32...")
        time.sleep(2)