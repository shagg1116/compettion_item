import cv2

cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)


roi_A3 = (190, 170, 270, 250)   # 正下方A3    c1
roi_A1 = (0,0,200,100)  # 左上角A1
roi_A2 = (220,120,250,240) # 右上角A2
roi_C1= (239,83,210,200)     #+是向左边
center = (335,236)
def calculate_roi_center(roi_area):
    x, y, w, h = roi_area
    return (x + w // 2, y + h // 2)
while True: 
    ret, frame = cap.read()
    if not ret:
        break

    #roi1
    x1, y1, w1, h1 = roi_A1
    cv2.rectangle(frame, (x1, y1), (x1+w1, y1+h1), (0,255,0), 2)

    #roi2
    x2, y2, w2, h2 = roi_A2
    cv2.rectangle(frame, (x2, y2), (x2+w2, y2+h2), (255,0,0), 2)
    
    #roi3
    x3, y3, w3, h3 = roi_A3
    cv2.rectangle(frame, (x3, y3), (x3+w3, y3+h3), (0,0,255), 2)

    #roi_C1
    x4, y4, w4, h4 = roi_C1
    cv2.rectangle(frame, (x4, y4), (x4+w4, y4+h4), (255,255,0), 2)
    
    center_C1 = calculate_roi_center(roi_C1)
    cv2.circle(frame, center_C1, 3, (0, 0, 255), -1)  # 红色实心小圆点

    cv2.imshow("Two Areas", frame)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
