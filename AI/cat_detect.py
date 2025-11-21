import cv2
face_cascade = cv2.CascadeClassifier('haarcascade_frontalcatface.xml')

# reads frames from a image
#img = cv2.imread("./test_images/t3.jpg")
# cap = cv2.VideoCapture(0)
# if not cap.isOpened():
#     print("Error: Could not open video stream.")
#     exit()
cap = cv2.VideoCapture('./test_images/c1.mp4')
if not cap.isOpened():
    print("Error: Could not open video stream.")
    exit()

# convert to gray scale of each frames
while True:
    ret, frame = cap.read()
    if not ret:
        print("Error: Could not read frame.")
        break

    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)

    # Detects faces of different sizes in the input image
    faces = face_cascade.detectMultiScale(gray, 
                                          scaleFactor=1.3,
                                          minNeighbors=10,
                                          minSize=(75, 75))

    for (x, y, w, h) in faces:
        # To draw a rectangle in a face
        cv2.rectangle(frame, (x, y), (x + w, y + h), (0,0,255), 3)
        cv2.rectangle(frame, (x, y - 40), (x + w, y), (0,0,255), -1)
        cv2.putText(frame, "Cat", (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)

    # Display an image in a window
    cv2.imshow('Cat Face Detection', frame)
    if cv2.waitKey(20) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()