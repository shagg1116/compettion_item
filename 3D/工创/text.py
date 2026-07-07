import cv2

cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

# 两个检测区域 [x, y, w, h]
area1 = [150, 300, 160, 160]
area2 = [220, 80, 200, 200]

while True:
    ret, frame = cap.read()
    if not ret:
        break

    # 画第一个区域 绿色
    x1, y1, w1, h1 = area1
    cv2.rectangle(frame, (x1, y1), (x1+w1, y1+h1), (0,255,0), 2)

    # 画第二个区域 红色
    x2, y2, w2, h2 = area2
    cv2.rectangle(frame, (x2, y2), (x2+w2, y2+h2), (0,0,255), 2)

    cv2.imshow("Two Areas", frame)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()