import cv2
import pickle
import requests
import time
import os

# --- CONFIGURATION ---
THINGSPEAK_API_KEY = "UPI1KHO101JR0OSI" # New Project 3 Key
THINGSPEAK_INTERVAL = 16.0      
CONFIDENCE_THRESHOLD = 80       
# ---------------------

def recognize_face():
    # Load Model (Assumes 'face_model.yml' exists in parent or current dir)
    model_path = '../Project_2_Voting/face_model.yml' 
    labels_path = '../Project_2_Voting/labels.pkl'
    
    if not os.path.exists(model_path):
        print(f"Error: Model not found at {model_path}")
        return

    recognizer = cv2.face.LBPHFaceRecognizer_create()
    recognizer.read(model_path)

    with open(labels_path, 'rb') as f:
        labels = pickle.load(f)

    cam = cv2.VideoCapture(0)
    face_cascade = cv2.CascadeClassifier(
        cv2.data.haarcascades + 'haarcascade_frontalface_default.xml'
    )
    
    last_thingspeak_time = 0

    print("Starting Home Surveillance...")
    print(f"Confidence Threshold: {CONFIDENCE_THRESHOLD}")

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
                status_text = f"Welcome: {name}"
                color = (0, 255, 0) # Green
                auth_val = "1"
            else:
                name = "Unknown"
                status_text = "Stranger Detected!"
                color = (0, 0, 255) # Red
                auth_val = "0"

            # Draw UI
            cv2.rectangle(frame, (x, y), (x+w, y+h), color, 2)
            cv2.putText(frame, f"{name} ({int(confidence)})", (x,y-10),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, color, 2)
            cv2.putText(frame, status_text, (10, 30),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, color, 2)
            
            # Log to ThingSpeak (Controls ESP)
            current_time = time.time()
            if current_time - last_thingspeak_time > THINGSPEAK_INTERVAL:
                try:
                    ts_url = f"https://api.thingspeak.com/update?api_key={THINGSPEAK_API_KEY}&field1={auth_val}"
                    print(f" sending Command to Cloud: {auth_val} ({status_text}) ...")
                    requests.get(ts_url, timeout=5.0)
                except Exception as e:
                    print(f"ThingSpeak Error: {e}")
                
                last_thingspeak_time = current_time

        cv2.imshow("Surveillance Cam", frame)
        if cv2.waitKey(1) & 0xFF == ord('q'): # 'q' to exit
            break
        if cv2.waitKey(1) == 27: # ESC to exit
            break

    cam.release()
    cv2.destroyAllWindows()

if __name__ == '__main__':
    recognize_face()
