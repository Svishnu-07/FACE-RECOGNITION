import cv2
import os
import numpy as np
import pickle

def train_model():
    print("Starting Training...")
    faces = []
    labels = []
    label_map = {}
    label_id = 0

    # Hardcoded path to media/faces
    base_dir = os.path.join(os.getcwd(), 'media', 'faces')
    print(f"Reading images from: {base_dir}")

    if not os.path.exists(base_dir):
        print(f"Error: Directory {base_dir} not found.")
        return

    for person in os.listdir(base_dir):
        person_path = os.path.join(base_dir, person)
        
        if not os.path.isdir(person_path):
            continue
            
        print(f"Processing: {person}")
        label_map[label_id] = person

        for img_name in os.listdir(person_path):
            img_path = os.path.join(person_path, img_name)
            try:
                # Read image in grayscale
                face = cv2.imread(img_path, cv2.IMREAD_GRAYSCALE)
                
                if face is None:
                    print(f"Warning: Could not read {img_path}")
                    continue
                    
                # LBPH expects same size images? Not strictly, but good practice. 
                # We'll trust the existing dataset is cropped faces.
                faces.append(face)
                labels.append(label_id)
            except Exception as e:
                print(f"Error processing {img_name}: {e}")

        label_id += 1

    if len(faces) == 0:
        print("No faces found to train.")
        return

    print(f"Training on {len(faces)} images for {len(label_map)} people...")
    recognizer = cv2.face.LBPHFaceRecognizer_create()
    recognizer.train(faces, np.array(labels))
    
    output_model = 'face_model.yml'
    output_labels = 'labels.pkl'
    
    recognizer.save(output_model)
    print(f"Model saved to {output_model}")

    with open(output_labels, 'wb') as f:
        pickle.dump(label_map, f)
    print(f"Labels saved to {output_labels}")
    print("Training Complete.")

if __name__ == "__main__":
    train_model()
