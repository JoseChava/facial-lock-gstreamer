import cv2 as cv

#Camera creation
camera = cv.VideoCapture(0)

#Configuration of face detector
detector = cv.FaceDetectorYN.create(
    "models/face_detection_yunet_2023mar.onnx",
    "",
    (320, 320),
    0.9, 
    0.3,
    5000
)

#Configuration o face recognizer
recognizer = cv.FaceRecognizerSF.create(
    "models/face_recognition_sface_2021dec.onnx",
    ""
)
while True:
    #Frame creation
    ok, frame = camera.read()

    #Verification of camera reading
    if not ok:
        print("Couldn't read the camera")
        break

    #Configuration of input image
    height, width = frame.shape[:2]
    detector.setInputSize((width, height))

    #Face detection
    _, face = detector.detect(frame)

    #Definition of key to end cycle and to store face biometrical information
    key = cv.waitKey(1) & 0xFF
    if key == ord("q"):
        break

    #Face embedding storage for comparison
    if key == ord("s"):
        #Face recognition
        if face is not None:
            face_align = recognizer.alignCrop(frame, face[0])
            embedding = recognizer.feature(face_align)
            storage = cv.FileStorage("data/jose.yml", cv.FILE_STORAGE_WRITE)
            storage.write("embedding", embedding)
            storage.release()
            print("Embedding saved")
        else:
            print("No face to align")

    # Visualize results
    cv.imshow('Live', frame)

#End of cycle
camera.release()
cv.destroyAllWindows()



