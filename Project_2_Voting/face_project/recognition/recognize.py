import cv2
import pickle
import requests
import time
import json

# --- CONFIGURATION ---
THINGSPEAK_API_KEY = "6XKXC8APYL8D0WIX" # Project 2 Voting Channel (WRITE KEY)
THINGSPEAK_CHANNEL_ID = "3206109"
THINGSPEAK_INTERVAL = 16.0      # 15s limit for free tier
CONFIDENCE_THRESHOLD = 80       # Increased to 80 to be more lenient
request_interval = 2.0          # Seconds between requests to avoid flooding
# ---------------------

def read_thingspeak_feed():
    try:
        url = f"https://api.thingspeak.com/channels/{THINGSPEAK_CHANNEL_ID}/feeds.json?results=2"
        print(f"Reading from ThingSpeak: {url} ...")
        response = requests.get(url, timeout=5.0)
        if response.status_code == 200:
            data = response.json()
            feeds = data.get('feeds', [])
            print(f"Last {len(feeds)} feeds from ThingSpeak:")
            for feed in feeds:
                print(f"  - Time: {feed['created_at']}, Field1 (Auth): {feed['field1']}, Field2 (Vote): {feed['field2']}")
        else:
            print(f"ThingSpeak Read Error: {response.status_code}")
    except Exception as e:
        print(f"ThingSpeak Read Logic Error: {e}")

def recognize_face():
    recognizer = cv2.face.LBPHFaceRecognizer_create()
    recognizer.read('face_model.yml')

    with open('labels.pkl', 'rb') as f:
        labels = pickle.load(f)

    cam = cv2.VideoCapture(0)
    face_cascade = cv2.CascadeClassifier(
        cv2.data.haarcascades + 'haarcascade_frontalface_default.xml'
    )
    
    last_thingspeak_time = 0
    last_esp_request_time = 0

    print("Starting Face Recognition...")
    print(f"Confidence Threshold: {CONFIDENCE_THRESHOLD}")
    print(f"Target ESP8266: {ESP_IP}")
    print("Reading initial state from ThingSpeak...")
    read_thingspeak_feed()

    while True:
        ret, frame = cam.read()
        if not ret:
            print("Failed to grab frame")
            break
            
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        faces = face_cascade.detectMultiScale(gray, 1.3, 5)

        for (x,y,w,h) in faces:
            face = gray[y:y+h, x:x+w]
            label_id, confidence = recognizer.predict(face)
            
            # Check Authorization
            if confidence < CONFIDENCE_THRESHOLD:
                name = labels[label_id]
                status_text = f"Authorized: {name}"
                color = (0, 255, 0) # Green
                auth_val = "1"
                cmd_endpoint = "/1"
            else:
                name = "Unknown"
                status_text = "Unauthorized"
                color = (0, 0, 255) # Red
                auth_val = "0"
                cmd_endpoint = "/0"

            # Draw UI
            cv2.rectangle(frame, (x, y), (x+w, y+h), color, 2)
            cv2.putText(frame, f"{name} ({int(confidence)})", (x,y-10),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, color, 2)
            cv2.putText(frame, status_text, (10, 30),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, color, 2)
            
            # Log to ThingSpeak (Field 1 - Auth Status)
            current_time = time.time()
            if current_time - last_thingspeak_time > THINGSPEAK_INTERVAL:
                try:
                    ts_url = f"https://api.thingspeak.com/update?api_key={THINGSPEAK_API_KEY}&field1={auth_val}"
                    print(f"Logging AUTH to ThingSpeak (Field 1): {auth_val} ...")
                    requests.get(ts_url, timeout=5.0)
                except Exception as e:
                    print(f"ThingSpeak Auth Log Error: {e}")
                
                last_thingspeak_time = current_time

        cv2.imshow("Live Recognition", frame)
        if cv2.waitKey(1) & 0xFF == ord('q'): # 'q' to exit
            break
        if cv2.waitKey(1) == 27: # ESC to exit
            break

    cam.release()
    cv2.destroyAllWindows()

if __name__ == '__main__':
    recognize_face()