import cv2
import numpy as np
import requests
import time
import threading
import platform
import subprocess
from ultralytics import YOLO

# --- CONFIG ---
URL = "http://172.20.10.2/mjpeg/1"
COOLDOWN = 4.0  # Seconds between voice announcements

# --- 1. ASYNC VOICE ENGINE ---
speech_lock = threading.Lock()

def speak_out(text):
    def run_speech():
        if speech_lock.locked(): return
        with speech_lock:
            try:
                if platform.system() == "Windows":
                    clean_text = text.replace("'", "")
                    cmd = f'PowerShell -Command "$s=New-Object -ComObject SAPI.SpVoice;$s.Speak(\'{clean_text}\')"'
                    subprocess.run(cmd, shell=True)
                else:
                    subprocess.run(["say" if platform.system() == "Darwin" else "espeak", text])
            except Exception as e: print(f"Speech error: {e}")
    threading.Thread(target=run_speech).start()

# --- 2. SPATIAL POSITIONING LOGIC ---
def get_spatial_label(box, w, h):
    coords = box.tolist()
    x1, y1, x2, y2 = coords
    cx, cy = (x1 + x2) / 2, (y1 + y2) / 2
    
    # Horizontal Position
    if cx < w / 3: h_pos = "on your left"
    elif cx > 2 * w / 3: h_pos = "on your right"
    else: h_pos = "straight ahead"
    
    # Vertical Position
    v_pos = "high" if cy < h / 3 else "low" if cy > 2 * h / 3 else ""
    return f"{v_pos} {h_pos}".strip()

# --- 3. MAIN EXECUTION ---
model = YOLO("yolo11n.pt")
last_msg = ""
last_speech_time = 0

print("Starting Synchronized Stream with Voice Assistant...")
stream = requests.get(URL, stream=True, timeout=5)

if stream.status_code == 200:
    bytes_data = bytes()
    for chunk in stream.iter_content(chunk_size=1024):
        bytes_data += chunk
        
        a = bytes_data.find(b'\xff\xd8')
        b = bytes_data.find(b'\xff\xd9')
        
        if a != -1 and b != -1:
            jpg = bytes_data[a:b+2]
            header_segment = bytes_data[:a].decode('ascii', errors='ignore')
            
            # Extract Distance from Custom Header
            dist_val = "N/A"
            if "X-Distance:" in header_segment:
                dist_val = header_segment.split("X-Distance:")[1].split("\r\n")[0].strip()
            
            bytes_data = bytes_data[b+2:] 

            img = cv2.imdecode(np.frombuffer(jpg, dtype=np.uint8), cv2.IMREAD_COLOR)
            
            if img is not None:
                h, w, _ = img.shape
                results = model(img, conf=0.45, imgsz=320, verbose=False)
                
                spatial_descriptions = []
                for r in results:
                    for box in r.boxes:
                        label = model.names[int(box.cls[0])]
                        direction = get_spatial_label(box.xyxy[0], w, h)
                        spatial_descriptions.append(f"{label} {direction}")

                # --- VOICE LOGIC ---
                top_items = list(dict.fromkeys(spatial_descriptions))[:2]
                current_msg = ""
                if top_items:
                    current_msg = "I see " + " and ".join(top_items)

                now = time.time()
                if current_msg != last_msg and current_msg != "":
                    if (now - last_speech_time) > COOLDOWN:
                        print(f"Assistant: {current_msg} (Dist: {dist_val}cm)")
                        speak_out(current_msg)
                        last_msg = current_msg
                        last_speech_time = now

                # Display Results
                annotated_frame = results[0].plot()
                cv2.putText(annotated_frame, f"Distance: {dist_val}cm", (10, 40), 
                            cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)
                
                cv2.imshow("Assisted Vision - Sync Stream", annotated_frame)
                
            if cv2.waitKey(1) & 0xFF == ord('q'):
                break
else:
    print("Failed to connect to ESP32")

cv2.destroyAllWindows()