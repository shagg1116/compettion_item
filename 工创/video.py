import serial
from ast import arg
import cv2
import numpy as np
import time 
from struct import pack
from collections import defaultdict,deque


#串口初始化
ser = serial.Serial(
    port="/dev/ttyUSB0", 
    baudrate = 115200,  
    bytesize = serial.EIGHTBITS,     # 数据位为8
    stopbits = serial.STOPBITS_ONE,  # 停止位为1
    parity   = serial.PARITY_NONE,   # 校验位为None 
    timeout  = 0
)

cap = cv2.VideoCapture("/dev/video0")
# 检查摄像头是否打开
if not cap.isOpened():
    print("打开摄像头失败！")
    exit()

# 用户配置参数
lower_red1 = np.array([173, 58, 0])
upper_red1 = np.array([179, 186, 255])
lower_red2 = np.array([141, 95, 0])
upper_red2 = np.array([179, 255, 255])
lower_green = np.array([74, 62, 96])
upper_green = np.array([81, 207, 255])
lower_blue = np.array([103, 64, 111])
upper_blue = np.array([122, 189, 255])

lower_red1_circle = np.array([0, 24, 131])
upper_red1_circle = np.array([22, 80, 255])
lower_red2_circle = np.array([134, 18, 100])
upper_red2_circle = np.array([179, 124, 255])
lower_green_circle = np.array([55, 130, 0])
upper_green_circle = np.array([65, 223, 255])
lower_blue_circle = np.array([107, 12, 0])
upper_blue_circle = np.array([138, 255, 255])

roi_A3 = (170, 130, 310, 290)   # 正下方A3    c1
roi_A1 = (0,0,200,100)  # 左上角A1
roi_A2 = (400, 0, 180,120) # 右上角A2
roi_C1= (195,95,300,290)
roi_C2_big= (235,63,210,220)    #+是向左边   第二个+是向上
roi_C2= (235,83,210,200)    #+是向左边   第二个+是向上
center_C1 = (295,240)

roi_B3 = (200, 210, 250, 230)   # A3 区域真正的对准的目标    
roi_B1 = (150,300,160,160)  # 左下角A1
roi_B2 = (330, 300, 160,160) # 右下角A2

roi_A1TOA3 = (0,100,190,300)#识别方向的区域

detection_area = [None, None, None,None, None, None]
detection_area[0] = roi_A1
detection_area[1] = roi_A2
detection_area[2] = roi_A3
detection_area[3] = roi_B1
detection_area[4] = roi_B2
detection_area[5] = roi_B3

# 颜色对应：0=红 1=绿 2=蓝
color_info = {
    0: ("RED", (0, 0, 255)),
    1: ("GREEN", (0, 255, 0)),
    2: ("BLUE", (255, 0, 0))
}

last_radius = 0  # 添加radius变量存储
last_color_code = None  # 添加color_code变量存储
debug = False

circle_params = {'min_radius': 60, 'max_radius': 65, 'param1': 25, 'param2': 14}


#计算ROI区域中心坐标
def calculate_roi_center(roi_area):
    x, y, w, h = roi_area
    return (x + w // 2, y + h // 2)
def detect_horizontal_line_angle(roi_img, img, offset_x, offset_y):
    gray_line = cv2.cvtColor(roi_img, cv2.COLOR_BGR2GRAY)
    gray_line = cv2.GaussianBlur(gray_line, (5, 5), 1)

    edges = cv2.Canny(gray_line, 50, 150)

    lines = cv2.HoughLinesP(
        edges,
        rho=1,
        theta=np.pi / 180,
        threshold=40,
        minLineLength=100,
        maxLineGap=10
    )

    if lines is None:
        return None

    best_line = None
    best_len = 0

    for line in lines:
        x1, y1, x2, y2 = line[0]
        dx = x2 - x1
        dy = y2 - y1

        length = np.sqrt(dx * dx + dy * dy)
        if length < best_len:
            continue

        angle = np.degrees(np.arctan2(dy, dx))#计算这条线和 X 轴的夹角

        # 统一到 -90 到 90，方便表示相对水平线的偏差
        if angle > 90:
            angle -= 180
        elif angle < -90:
            angle += 180

        # 只要接近水平的线
        if abs(angle) <= 30:
            best_len = length
            best_line = (x1, y1, x2, y2, angle)

    if best_line is None:
        return None

    x1, y1, x2, y2, angle = best_line

    if debug:
        cv2.line(
            img,
            (x1 + offset_x, y1 + offset_y),
            (x2 + offset_x, y2 + offset_y),
            (0, 255, 255),
            2
        )
    angle = angle+1.5
    print(f"角度: {angle}")
    return angle
kernel_size = 3
kernel = np.ones((kernel_size, kernel_size), np.uint8)#NumPy 函数，创建一个所有元素都是 1 的数组3*3
#检测圆和颜色，再将其合并，选取最大的色块 待颜色与位置准确后，再发送数据
def run_wukuaiyuanxin_1(detection_area,is_circle :bool , line_enable = False):
    global cap, last_radius, last_color_code
    global circle_params
    global kernel
    ret, img = cap.read()
    if not ret:
        print("无法读取摄像头帧")
        time.sleep(0.01)  # 防止CPU占用过高
        return None,None
    # 初始化变量
    x, y, w, h = detection_area#检测区域
    if debug and line_enable is False:
        cv2.rectangle(img, (x, y), (x+w, y+h), (0, 100, 0), 2)


    roi_img = img[y:y+h, x:x+w]#NumPy 数组切片操作：取 y 到 y+h 行， x 到 x+w 列的区域
    
    #图像转换为灰度图和HSV图
    #gray = cv2.cvtColor(roi_img, cv2.COLOR_BGR2GRAY)#转为灰度图
    #gray = cv2.GaussianBlur(gray, (9, 9), 2, 2)#高斯模糊 降噪、平滑图像
    hsv_img = cv2.cvtColor(roi_img, cv2.COLOR_BGR2HSV)#转为HSV图

    #颜色检测
    #red_mask1 = cv2.inRange(hsv_img, lower_red1, upper_red1)
    #red_mask2 = cv2.inRange(hsv_img, lower_red2, upper_red2)
    #red_mask = cv2.bitwise_or(red_mask1, red_mask2)
    red_mask = cv2.inRange(hsv_img, lower_red1, upper_red1)
    green_mask = cv2.inRange(hsv_img, lower_green, upper_green)
    blue_mask = cv2.inRange(hsv_img, lower_blue, upper_blue)

    #圆检测
    if is_circle:
        red_area = cv2.countNonZero(red_mask)
        green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)
        max_area = max(red_area, green_area, blue_area)
        if max_area < 90:
            # print("无法找到颜色圆")
            return None, None, img
        if max_area == red_area:
            color_code = 0
            target_mask = red_mask
        elif max_area == green_area:
            color_code = 1
            target_mask = green_mask
        else:
            color_code = 2
            target_mask = blue_mask
            # 只处理最大颜色的 mask，速度比三个颜色都处理快很多
        target_mask = cv2.erode(target_mask, kernel, iterations=1)
        target_mask = cv2.dilate(target_mask, kernel, iterations=2)

        contours, _ = cv2.findContours(target_mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        if not contours:
            return None, None, img

        best_contour = max(contours, key=cv2.contourArea)
        best_area = cv2.contourArea(best_contour)
        if best_area < 90:
            return None, None, img

        (cx, cy), radius = cv2.minEnclosingCircle(best_contour)

        minRadius = circle_params['min_radius']
        maxRadius = circle_params['max_radius']
        if radius < minRadius or radius > maxRadius:
            return color_code, None, img

        center = (int(cx) + x, int(cy) + y)

        if debug:
            cv2.circle(img, center, int(radius), color_info[color_code][1], 2)
            cv2.circle(img, center, 3, (0, 0, 255), -1)

            bx, by, bw, bh = cv2.boundingRect(best_contour)
            cv2.rectangle(
                img,
                (x + bx, y + by),
                (x + bx + bw, y + by + bh),
                color_info[color_code][1],
                2
            )

        return color_code,center,img
    else:
        red_area = cv2.countNonZero(red_mask)
        green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)

        # 确定主颜色
        color_code = 4
        max_area = max(red_area, green_area, blue_area)
        if max_area < 80:
            return None,None,img
        if max_area == red_area:
            color_code = 0
            target_mask = red_mask
        elif max_area == green_area:
            color_code = 1
            target_mask = green_mask
        else:
            color_code = 2
            target_mask = blue_mask

        #formatted_data = f"00000000{color_code}00"  # X和Y坐标设为0，半径设为0 还是沿用前面的格式
        if color_code != 4:
            #print(f"发送的物块数据: {color_code}")
            if debug:
                # 找色块轮廓，获取最大外接矩形
                contours, _ = cv2.findContours(target_mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
                if contours:
                    # 取面积最大的色块
                    max_contour = max(contours, key=cv2.contourArea)
                    bx, by, bw, bh = cv2.boundingRect(max_contour)
                    # 转为原图坐标
                    rect_x = x + bx
                    rect_y = y + by
                    rect_w = bw
                    rect_h = bh
                     # ========= 在原图框出颜色 =========
                    name, color_rgb = color_info[color_code]
                    cv2.rectangle(img, (rect_x, rect_y), (rect_x + rect_w, rect_y + rect_h), color_rgb, 2)
                    #cv2.imshow("Result", img)
                    #cv2.waitKey(100)
            center = (0,0)
            return color_code,center,img
        else:
            #print("无法检测到圆")
            #print("无法检测到颜色")
            return None,None,img
#检测圆和颜色，再将其合并，选取最大的色块 待颜色与位置准确后，再发送数据
def run_wukuaiyuanxin_2(detection_area,is_circle :bool , line_enable = False):
    global cap, last_radius, last_color_code
    global circle_params
    ret, img = cap.read()
    if not ret:
        print("无法读取摄像头帧")
        time.sleep(0.01)  # 防止CPU占用过高
        return None,None
    # 初始化变量
    x, y, w, h = detection_area#检测区域
    if line_enable is False:
        
        cv2.rectangle(img, (x, y), (x+w, y+h), (0, 100, 0), 2)


    roi_img = img[y:y+h, x:x+w]#NumPy 数组切片操作：取 y 到 y+h 行， x 到 x+w 列的区域
    kernel_size = 3
    kernel = np.ones((kernel_size, kernel_size), np.uint8)#NumPy 函数，创建一个所有元素都是 1 的数组3*3
    #图像转换为灰度图和HSV图
    gray = cv2.cvtColor(roi_img, cv2.COLOR_BGR2GRAY)#转为灰度图
    gray = cv2.GaussianBlur(gray, (9, 9), 2, 2)#高斯模糊 降噪、平滑图像
    hsv_img = cv2.cvtColor(roi_img, cv2.COLOR_BGR2HSV)#转为HSV图

    #颜色检测
    #red_mask1 = cv2.inRange(hsv_img, lower_red1, upper_red1)
    #red_mask2 = cv2.inRange(hsv_img, lower_red2, upper_red2)
    #red_mask = cv2.bitwise_or(red_mask1, red_mask2)
    red_mask = cv2.inRange(hsv_img, lower_red1, upper_red1)
    green_mask = cv2.inRange(hsv_img, lower_green, upper_green)
    blue_mask = cv2.inRange(hsv_img, lower_blue, upper_blue)

    # 形态学操作 腐蚀去除边缘噪点 膨胀恢复主体形状 整体效果是 平滑边缘、去除杂点
    red_mask = cv2.erode(red_mask, kernel, iterations=1)
    red_mask = cv2.dilate(red_mask, kernel, iterations=2)
    green_mask = cv2.erode(green_mask, kernel, iterations=2)
    green_mask = cv2.dilate(green_mask, kernel, iterations=5)
    blue_mask = cv2.erode(blue_mask, kernel, iterations=1)
    blue_mask = cv2.dilate(blue_mask, kernel, iterations=2)
    #圆检测
    if is_circle:
        color_masks = [
        (0, red_mask),
        (1, green_mask),
        (2, blue_mask),
        ]
        best_color = None
        best_contour = None
        best_area = 0
        for color_code, mask in color_masks:
            contours, _ = cv2.findContours(mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
            if not contours:
                continue
            contour = max(contours, key=cv2.contourArea)
            area = cv2.contourArea(contour)
            if area > best_area:
                best_area = area
                best_color = color_code
                best_contour = contour
        if best_contour is None or best_area < 90:
            print("无法找到颜色圆")
            return best_area, None, img
        #min_radius:最小半径，max_radius:最大半径，param1:Canny 边缘检测的高阈值，param2:累加器阈值（越小越容易检测到圆）
         #使用霍夫变换检测图像中的圆形  参数使用到了上面定义的circle_params参数
        #cv2.HOUGH_GRADIENT:梯度霍夫变换，用于检测图像中的圆形 1累加器分辨率与图像分辨率的比值 20:累加器阈值（越小越容易检测到圆）
        #param1:Canny 边缘检测的高阈值，param2:累加器阈值（越小越容易检测到圆）
        #minRadius:最小半径，maxRadius:最大半径
        circles = cv2.HoughCircles(
            gray, cv2.HOUGH_GRADIENT, 1, 20,
            param1=circle_params['param1'],
            param2=circle_params['param2'],
            minRadius=circle_params['min_radius'],
            maxRadius=circle_params['max_radius']
        )
        if circles is not None:
            circles = np.uint16(np.around(circles))#np.around(circles)对数组中的每个元素四舍五入
            circle_list = circles[0, :]
            total_circles = len(circle_list)  # 总圆数量
            for idx,i in enumerate(circle_list):
                center = (i[0] + x, i[1] + y)#转为原图的坐标
                radius = i[2]#圆的半径
                last_radius = radius  # 保存半径值
            #formatted_data = f"{center[0]:04}{center[1]:04}{color_code}{radius:01}"#center[0]:04 4位数字，不足补0
            if debug:
                cv2.circle(img, center, int(radius), color_info[best_color][1], 2)
                cv2.circle(img, center, 3, (0, 0, 255), -1)

                bx, by, bw, bh = cv2.boundingRect(best_contour)
                cv2.rectangle(
                    img,
                    (x + bx, y + by),
                    (x + bx + bw, y + by + bh),
                    color_info[best_color][1],
                    2
                )
            return best_color,center,img
        else:
            return None, None,img
    else:
        red_area = cv2.countNonZero(red_mask)
        green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)

        # 确定主颜色
        color_code = 4
        max_area = max(red_area, green_area, blue_area)
        if max_area < 80:
            return None,None,img
        if max_area == red_area:
            color_code = 0
            target_mask = red_mask
        elif max_area == green_area:
            color_code = 1
            target_mask = green_mask
        else:
            color_code = 2
            target_mask = blue_mask

        #formatted_data = f"00000000{color_code}00"  # X和Y坐标设为0，半径设为0 还是沿用前面的格式
        if color_code != 4:
            #print(f"发送的物块数据: {color_code}")
            if debug:
                # 找色块轮廓，获取最大外接矩形
                contours, _ = cv2.findContours(target_mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
                if contours:
                    # 取面积最大的色块
                    max_contour = max(contours, key=cv2.contourArea)
                    bx, by, bw, bh = cv2.boundingRect(max_contour)
                    # 转为原图坐标
                    rect_x = x + bx
                    rect_y = y + by
                    rect_w = bw
                    rect_h = bh
                     # ========= 在原图框出颜色 =========
                    name, color_rgb = color_info[color_code]
                    cv2.rectangle(img, (rect_x, rect_y), (rect_x + rect_w, rect_y + rect_h), color_rgb, 2)
                    #cv2.imshow("Result", img)
                    #cv2.waitKey(100)
            center = (0,0)
            return color_code,center,img
        else:
            #print("无法检测到圆")
            #print("无法检测到颜色")
            return None,None,img

circle_params_C2 = {'min_radius': 32, 'max_radius': 34, 'param1': 25, 'param2': 15}

def run_circle_only(detection_area,is_circle = True):
    global cap, last_radius, last_color_code
    global circle_params_C2
    ret, img = cap.read()
    if not ret:
        print("无法读取摄像头帧")
        time.sleep(0.01)  # 防止CPU占用过高
        return None, None, None, img
    line_roi_h1 = int(480 * 0.45)
    line_roi_h2 = int(480 * 0.75)
    line_roi_x1 = int(640 * 0.2)
    line_roi_x2 = int(640 * 0.8)
    
    line_roi_img = img[line_roi_h1:line_roi_h2, line_roi_x1:line_roi_x2]
    line_angle = detect_horizontal_line_angle(line_roi_img, img, line_roi_x1, line_roi_h1)#直线检测
    cv2.rectangle(
        img,
        (line_roi_x1, line_roi_h1),
        (line_roi_x2, line_roi_h2),
        (0, 100, 0),
        2
    )
    # 初始化变量
    x, y, w, h = detection_area#检测区域
    cv2.rectangle(img, (x, y), (x+w, y+h), (0, 100, 0), 2)


    roi_img = img[y:y+h, x:x+w]#NumPy 数组切片操作：取 y 到 y+h 行， x 到 x+w 列的区域
    kernel_size = 3
    kernel = np.ones((kernel_size, kernel_size), np.uint8)#NumPy 函数，创建一个所有元素都是 1 的数组3*3


    #图像转换为灰度图和HSV图
    gray = cv2.cvtColor(roi_img, cv2.COLOR_BGR2GRAY)#转为灰度图
    gray = cv2.GaussianBlur(gray, (9, 9), 2, 2)#高斯模糊 降噪、平滑图像
    hsv_img = cv2.cvtColor(roi_img, cv2.COLOR_BGR2HSV)#转为HSV图

    #圆检测
    if is_circle:
         # #颜色检测
        red_mask1 = cv2.inRange(hsv_img, lower_red1_circle, upper_red1_circle)
        red_mask2 = cv2.inRange(hsv_img, lower_red2_circle, upper_red2_circle)
        red_mask = cv2.bitwise_or(red_mask1, red_mask2)
        #green_mask = cv2.inRange(hsv_img, lower_green, upper_green)
        blue_mask = cv2.inRange(hsv_img, lower_blue_circle, upper_blue_circle)

        # # 形态学操作 腐蚀去除边缘噪点 膨胀恢复主体形状 整体效果是 平滑边缘、去除杂点
        red_mask = cv2.erode(red_mask, kernel, iterations=1)
        red_mask = cv2.dilate(red_mask, kernel, iterations=2)
        #green_mask = cv2.erode(green_mask, kernel, iterations=2)
        #green_mask = cv2.dilate(green_mask, kernel, iterations=5)
        blue_mask = cv2.erode(blue_mask, kernel, iterations=1)
        blue_mask = cv2.dilate(blue_mask, kernel, iterations=2)

        # 计算颜色区域面积
        red_area = cv2.countNonZero(red_mask)#cv2.bitwise_and保留 两者重叠的部分  cv2.countNonZero 统计数组中 非零像素的个数
        # green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)
        #print(f"red_area: {red_area}, blue_area: {blue_area}")
            # 确定主颜色
        max_area = max(red_area,blue_area)
        color_code = 1
        center = (0,0)
        last_color_code = color_code  # 保存颜色代码
        #min_radius:最小半径，max_radius:最大半径，param1:Canny 边缘检测的高阈值，param2:累加器阈值（越小越容易检测到圆）
         #使用霍夫变换检测图像中的圆形  参数使用到了上面定义的circle_params参数
        #cv2.HOUGH_GRADIENT:梯度霍夫变换，用于检测图像中的圆形 1累加器分辨率与图像分辨率的比值 20:累加器阈值（越小越容易检测到圆）
        #param1:Canny 边缘检测的高阈值，param2:累加器阈值（越小越容易检测到圆）
        #minRadius:最小半径，maxRadius:最大半径
        circles = cv2.HoughCircles(
            gray, cv2.HOUGH_GRADIENT, 1, 20,
            param1=circle_params_C2['param1'],
            param2=circle_params_C2['param2'],
            minRadius=circle_params_C2['min_radius'],
            maxRadius=circle_params_C2['max_radius']
        )
        if circles is not None:
            circles = np.uint16(np.around(circles))#np.around(circles)对数组中的每个元素四舍五入
            circle_list = circles[0, :]
            total_circles = len(circle_list)  # 总圆数量
            for idx,i in enumerate(circle_list):
                center = (i[0] + x, i[1] + y)#转为原图的坐标
                radius = i[2]#圆的半径
                last_radius = radius  # 保存半径值
                #print(f"半径: {radius}")
                mask = np.zeros_like(gray)#NumPy 函数，创建一个与输入数组形状相同的全零数组
                cv2.circle(mask, (i[0], i[1]), radius, 255, -1)#在一个空白的图上画圆

                

                #formatted_data = f"{center[0]:04}{center[1]:04}{color_code}{radius:01}"#center[0]:04 4位数字，不足补0
                if debug:
                    #print(f"发送的物块圆心: {center} 颜色: {color_code}")
                    cv2.circle(img, (i[0] + x, i[1] + y), radius, 255, 2)
                    cv2.circle(img, center, 3, (0, 0, 255), -1)  # 红色实心小圆点
                   
                    #cv2.imshow("Result", img)
                    #cv2.waitKey(50)
                    #cv2.waitKey(100)
                return color_code, center, line_angle, img
        else:
            #print("无法检测到圆")
            if line_angle is not None:
                return None, None, line_angle, img
            return None, None, None, img
    else:
        red_mask1 = cv2.inRange(hsv_img, lower_red1, upper_red1)
        red_mask2 = cv2.inRange(hsv_img, lower_red2, upper_red2)
        red_mask = cv2.bitwise_or(red_mask1, red_mask2)
        green_mask = cv2.inRange(hsv_img, lower_green, upper_green)
        blue_mask = cv2.inRange(hsv_img, lower_blue, upper_blue)

          # # 形态学操作 腐蚀去除边缘噪点 膨胀恢复主体形状 整体效果是 平滑边缘、去除杂点
        red_mask = cv2.erode(red_mask, kernel, iterations=1)
        red_mask = cv2.dilate(red_mask, kernel, iterations=2)
        green_mask = cv2.erode(green_mask, kernel, iterations=2)
        green_mask = cv2.dilate(green_mask, kernel, iterations=5)
        blue_mask = cv2.erode(blue_mask, kernel, iterations=1)
        blue_mask = cv2.dilate(blue_mask, kernel, iterations=2)
       
        # 计算颜色区域面积
        red_area = cv2.countNonZero(red_mask)#cv2.bitwise_and保留 两者重叠的部分  cv2.countNonZero 统计数组中 非零像素的个数
        green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)
        print(f"green_area: {green_area}")
        max_area = max(red_area,blue_area)
        color_code = 1
        center = (0,0)
        if max_area == red_area and red_area > 100:
            color_code = 0
            target_mask = red_mask
            return color_code,center,None,img
        # elif max_area == green_area:
        #     color_code = 1
        #     target_mask = green_mask
        elif max_area == blue_area and blue_area > 100:
            color_code = 2
            target_mask = blue_mask
            return color_code,center,None,img
        contours, _ = cv2.findContours(green_mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        if contours:
            # 取面积最大的色块
            max_contour = max(contours, key=cv2.contourArea)
            bx, by, bw, bh = cv2.boundingRect(max_contour)
            # 转为原图坐标
            rect_x = x + bx
            rect_y = y + by
            rect_w = bw
            rect_h = bh
                # ========= 在原图框出颜色 =========
            color_code = 1
            name, color_rgb = color_info[color_code]
            if debug:
                cv2.rectangle(img, (rect_x, rect_y), (rect_x + rect_w, rect_y + rect_h), color_rgb, 2)
            center = (rect_x + rect_w // 2, rect_y + rect_h // 2)

            return color_code, center, None,img
        else:
            return None, None, None,img



#循环到检测成功，is_only:是否只检测颜色，不检测圆
last_center = (0,0)
last_distance = None
A3_init_last_center = None
circle_center_history_map = defaultdict(lambda: deque(maxlen=5))
circle_color_history_map = defaultdict(lambda: deque(maxlen=3))
circle_motion_guard_map = defaultdict(lambda: {
    "moving": False,
    "last_center": None,
    "last_dist": None,
    "move_count": 0,
    "stable_center": None,
    "stable_count": 0,
})
#is_circcle 选择颜色识别还是圆环
#is_timeout:颜色识别不到是否开启A3圆环检测
#single_timeout_ms:超时时间
#is_circcle_in_color:是否要判断圆心是否在色块内
def detect_color_only_or_all(detection_area, is_circle :bool, is_timeout = False, single_timeout_ms=500 ,guard_enable = True,is_ALL_Timeout=False,line_enable=False):
    global last_center  # 新增这一行，声明使用全局变量
    global A3_init_last_center
    global circle_center_history_map
    global circle_color_history_map
    global circle_motion_guard_map
    first_center = None
    color_history = []
    stable_count = 0
    last_detection_time = None#上次检测的时间
    error_count = 0 #为了减少打印次数设计的
    timeout_count = 0 #在识别不到颜色时，识别A3的次数
    distance_err = 0
    stability_settings = {
        'max_pixel_move': 9,#中心点的距离稳定
        'color_stable_threshold': 2,#颜色识别稳定的次数
        'center_stable_threshold': 4,#中心识别稳定的次数
        'color_confidence': 0.7
    }
    All_Timeout_ms = 150
    start_time = cv2.getTickCount()
    while True:
        current_time = cv2.getTickCount()
        if is_circle is False:
            current_color,_,img = run_wukuaiyuanxin_1(detection_area,False)
            if current_color is None:
                if is_ALL_Timeout: #总运行时长的退出  在A123不执行
                    elapsed_time = (current_time - start_time) / cv2.getTickFrequency() * 1000  # 毫秒
                    if elapsed_time >= All_Timeout_ms:
                        return None,None,img
                if last_detection_time is None:#识别不到颜色校准
                    last_detection_time = cv2.getTickCount()
                if is_timeout and last_detection_time is not None:
                        print("无法找到颜色")
                        timeout_count+=1
                        if timeout_count > 1:
                            timeout_count = 0
                            return None,None,img
                continue
            last_detection_time = current_time
            color_history.append(current_color)
            if len(color_history) >= stability_settings['color_stable_threshold']:
                color_counter = defaultdict(int)
                for color in color_history:
                    color_counter[color] += 1
                
                most_common_color = max(color_counter.items(), key=lambda x: x[1])[0]
                confidence = color_counter[most_common_color] / len(color_history)
                
                if confidence >= stability_settings['color_confidence']:
                    final_color = most_common_color
                    print(f"颜色识别稳定: {most_common_color}")
                    return final_color,None,img
        else:
            #if guard_enable:
            #    current_color, current_center ,img= run_wukuaiyuanxin_2(detection_area,True,line_enable)
            #else:
            current_color, current_center ,img= run_wukuaiyuanxin_1(detection_area,True,line_enable)
            
            #print(f"颜色稳定判断{current_color}")
            #print(f"圆心稳定判断{current_center}")
            roi_key = tuple(detection_area)#将roi_key作为一个名字
            guard = circle_motion_guard_map[roi_key]
            if current_color is None or current_center is None:
                if debug:
                    cv2.imshow("Result", img)
                    cv2.waitKey(1)
                guard["stable_center"] = None
                guard["stable_count"] = 0
                circle_center_history_map[roi_key].clear()
                circle_color_history_map[roi_key].clear()
                return None, None, img
            A3_init_last_center = current_center
            #防止误识别
            if detection_area == roi_A3:
                roi_center = calculate_roi_center(roi_B3)
            else:
                roi_center = calculate_roi_center(detection_area)
            # 中心点滑动平均 
            circle_center_history_map[roi_key].append(
                (float(current_center[0]), float(current_center[1]))
            )

            avg_x = sum(p[0] for p in circle_center_history_map[roi_key]) / len(circle_center_history_map[roi_key])
            avg_y = sum(p[1] for p in circle_center_history_map[roi_key]) / len(circle_center_history_map[roi_key])
            filtered_center = (int(avg_x), int(avg_y))
            if guard_enable:

                CENTER_STABLE_DIST = 8.0  #5
                CENTER_STABLE_CONFIRM = 3  #
                MOVE_AWAY_DELTA = 4
                MOVE_AWAY_CONFIRM = 1

                # CENTER_STABLE_DIST = 5.0
                # CENTER_STABLE_CONFIRM = 4
                # MOVE_AWAY_DELTA = 2
                # MOVE_AWAY_CONFIRM = 2
                    # 等待圆心稳定后，才允许返回坐标
                stable_center = guard["stable_center"]
                if stable_center is None:
                    guard["stable_center"] = current_center
                    guard["stable_count"] = 1
                    return current_color, None, img

                stable_dx = float(current_center[0]) - float(stable_center[0])
                stable_dy = float(current_center[1]) - float(stable_center[1])
                stable_move = np.sqrt(stable_dx ** 2 + stable_dy ** 2)
                print(f"稳定差: {stable_move}")

                if stable_move <= CENTER_STABLE_DIST:
                    guard["stable_count"] += 1
                else:
                    guard["stable_count"] = 0
                    circle_center_history_map[roi_key].clear()
                    circle_color_history_map[roi_key].clear()
                guard["stable_center"] = current_center
                if guard["stable_count"] < CENTER_STABLE_CONFIRM:
                    #print("稳中")
                    return current_color, None, img

                # 当前圆心到 ROI 中心的距离
                raw_dx = float(current_center[0]) - float(roi_center[0])
                raw_dy = float(current_center[1]) - float(roi_center[1])
                raw_dist = np.sqrt(raw_dx ** 2 + raw_dy ** 2)
                 # 如果圆心距离 ROI 中心连续变大，说明圆心在远离目标，清空稳定判断
                last_dist = guard["last_dist"]
                if last_dist is not None:
                    #cha = raw_dist - last_dist
                    #print(f"ca{cha}")
                    if raw_dist - last_dist > MOVE_AWAY_DELTA:
                        guard["move_count"] += 1
                    else:
                        guard["move_count"] = 0

                    if guard["move_count"] >= MOVE_AWAY_CONFIRM:
                        print("触发保护")
                        guard["stable_center"] = None
                        guard["stable_count"] = 0
                        guard["move_count"] = 0
                        circle_center_history_map[roi_key].clear()
                        circle_color_history_map[roi_key].clear()
                        guard["last_dist"] = raw_dist
                        return current_color, None, img
                else:
                    guard["move_count"] = 0
                guard["last_dist"] = raw_dist

            
            # 颜色滑动众数，避免单帧误判导致 A3 颜色变化误触发
            #circle_color_history_map[roi_key].append(current_color)
            #color_counter = defaultdict(int)
            #for color in circle_color_history_map[roi_key]:
            #    color_counter[color] += 1

            #filtered_color = max(color_counter.items(), key=lambda x: x[1])[0]

            return current_color, filtered_center, img
circle_center_history_map_C2 = defaultdict(lambda: deque(maxlen=3))
circle_color_history_map_C2 = defaultdict(lambda: deque(maxlen=3))
circle_motion_guard_map_C2 = defaultdict(lambda: {
    "aligned": False,
    "moving": False,
    "last_center": None,
    "last_dist": None,
    "move_count": 0,
    "stop_count": 0,
})
def detect_C2(detection_area, is_circle :bool = True,isnot_color_center:bool = True):
    global last_center  # 新增这一行，声明使用全局变量
    global last_distance
    global circle_center_history_map
    global circle_color_history_map
    global circle_motion_guard_map
    first_center = None
    color_history = []
    stable_count = 0
    last_detection_time = None#上次检测的时间
    error_count = 0 #为了减少打印次数设计的
    timeout_count = 0 #在识别不到颜色时，识别A3的次数
    distance_err = 0
    stability_settings = {
        'max_pixel_move': 8,#中心点的距离稳定
        'color_stable_threshold': 3,#颜色识别稳定的次数
        'center_stable_threshold': 3,#中心识别稳定的次数
        'color_confidence': 0.7
    }
    while True:
        current_time = cv2.getTickCount()
        if is_circle:
            current_color, current_center ,line_angle,img= run_circle_only(detection_area,isnot_color_center)
            if current_color == 0 or current_color == 2:
                return current_color, current_center,line_angle,img
            #print(f"颜色稳定判断{current_color}")
            #print(f"圆心稳定判断{current_center}")
            if current_color is None or current_center is None:
                error_count+=1
                if error_count > 3:
                    error_count = 0
                    #print("检测不到圆")
                    if debug:
                        cv2.imshow("Result", img)
                        cv2.waitKey(1)
                if line_angle is not None:
                    return None, None, line_angle,img
                return None, None, None,img
            roi_key = tuple(detection_area)#将roi_key作为一个名字
            # 中心点滑动平均 
            circle_center_history_map[roi_key].append(
                (float(current_center[0]), float(current_center[1]))
            )

            avg_x = sum(p[0] for p in circle_center_history_map[roi_key]) / len(circle_center_history_map[roi_key])
            avg_y = sum(p[1] for p in circle_center_history_map[roi_key]) / len(circle_center_history_map[roi_key])
            filtered_center = (int(avg_x), int(avg_y))
            #
            
            # 颜色滑动众数，避免单帧误判导致 A3 颜色变化误触发
            circle_color_history_map[roi_key].append(current_color)
            color_counter = defaultdict(int)
            for color in circle_color_history_map[roi_key]:
                color_counter[color] += 1

            filtered_color = max(color_counter.items(), key=lambda x: x[1])[0]

            return filtered_color, filtered_center, line_angle, img

#检测圆盘每个颜色所处的位置
def detect_A1_A2_A3(A3_Init, A3_new_last):
    # 检测A1和A2，直到成功为止
    while True:
        A1,_,_ = detect_color_only_or_all(roi_A1,False,True,20)
        A2,_,_ = detect_color_only_or_all(roi_A2,False,True,20)
        # 如果颜色相同则重新检测一次
        if A1 is None or A2 is None:
            A3_new,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
            if A3_new != None:
                send_color(A3_new,A3_center_new,roi_B3)
                if A3_new != A3_Init and A3_new != A3_new_last:
                    A3_Init = A3_new_last
                    print(f"A3_Init 更新为: {A3_Init}")
            continue
        if A1 == A2:
            print("两个区域颜色相同，重新检测...")
            continue
        break
    
     # 通过排除法计算A3
    all_colors = {0,1,2}
    detected_colors = {A1, A2}
    remaining_colors = all_colors - detected_colors
    A3 = remaining_colors.pop() if len(remaining_colors) == 1 else None#.pop()移除并返回集合中的一个元素
    
    return A1, A2, A3,A3_Init
def send_color(color_new,center_new,roi,angle=None):
    center = calculate_roi_center(roi)
    dx = int(center_new[0]) - int(center[0])#为了匹配下位机的坐标
    dy = int(center_new[1]) - int(center[1])
    difference_center = (dx - 1, dy)
    print(f"差值{difference_center}")
    color = [[0, 0], [0, 0], [0, 0]]
    if angle is not None:
        color[0] = (angle,0)
    color[color_new] = difference_center
    bytes_content = b'\xAA\x5A\xA0'
    #red
    bytes_content += b'\xC0'
    bytes_content += pack("<h",int(color[0][0]))
    bytes_content += pack("<h",int(color[0][1]))
    #green
    bytes_content += b'\xC1'
    bytes_content += pack("<h",int(color[1][0]))
    bytes_content += pack("<h",int(color[1][1]))
    #blue
    bytes_content += b'\xC2'
    bytes_content += pack("<h",int(color[2][0]))
    
    bytes_content += pack("<h",int(color[2][1]))
    bytes_content += b'\xBB'
    ser.write(bytes_content)
def send_AAA(A,clock):
    bytes_content = b'\xAA\x5A\xA1'
    for i in range(3):
        bytes_content += pack("<h",int(A[i])+1)
        print(f"A_ord:{int(A[i]+1)}")
    bytes_content += pack("<h",int(clock))
    bytes_content += b'\x00\x00\x00'
    temp = 0
    for i in range(2):
        bytes_content += pack("<h",int(temp))
    bytes_content += b'\xBB'
    ser.write(bytes_content)
data = None
data_last = None
data_text = 0xE1
clock = None#默认顺时针
A_all = None#A1,A2,A3
A_order = [0,1,4,0,1,2]
second_ring = 0 #第二个圈的标志位
def REV_data():
    global A_order
    data = ser.read(1)
    if len(data) == 0:
        return None
    #data = data.decode()
    print(f"data:{data}")
    data_int = int.from_bytes(data, byteorder='big')
    print(hex(data_int))
    if data_int == 0xA1 or data_int == 0xB1 or data_int == 0xB2 or data_int == 0xC1 or data_int == 0xAA or data_int == 0xBB or data_int == 0xF1 or data_int == 0xC3:
        data_last = data_int
        print(f"mode{data_int}")
        return data_int
    for i in range(3):
        if (data_int & 0xF0) == (0xD0+0x10*i):
            last_num = data_int & 0x0F
            A_order[i] = ((last_num >> 2) & 0x03) - 1
            A_order[i+3] = (last_num & 0x03) - 1
            print(f"提取数字：{A_order[i]},{A_order[i+3]}已存入 A_order[{i},{i+3}]")
            return None
    return None
A3_send_center_history = deque(maxlen=3)
A3_last_send_color = None
A3_predict_send_count = 0
def send_A3_and_record(color, center):
    global A3_send_center_history
    global A3_last_send_color

    send_color(color, center, roi_B3)
    A3_send_center_history.append(
        (float(center[0]), float(center[1]))
    )
    A3_last_send_color = color
def task_1(target_color):
    global A_all
    global A3_init_last_center
    global clock
    global A3_predict_send_count,A3_last_send_color
    global A3_send_center_history
    target_color = target_color-1#匹配我的颜色
    A123_flag = True
    is_ok = None
    A3_init_missing_count = 0
    rotation = None
    A3_new_last = None
    while True:
        A3_Init,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
        if A3_center_new !=None:
            break
    send_color(A3_Init,A3_center_new,roi_B3)
    while True:
        A3_Init_2,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
        if A3_center_new !=None:
            break
    send_color(A3_Init_2,A3_center_new,roi_B3)
    if A3_Init != A3_Init_2:
        A3_Init = A3_Init_2
    #发位置，等待A3颜色变化
    print(f"发送A3颜色{A3_Init}中心{A3_center_new}")
    while True:
        data_temp = REV_data()
        if data_temp == 0xAA:
            is_ok = 0xAA
        A3_new,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
        if A3_new !=None:
            # 还检测到旧 A3 颜色，持续更新它最后一次出现的坐标
            if A3_new == A3_Init:
                A3_init_missing_count = 0
            # 再次检测到新颜色
            elif A3_new != A3_new_last and A3_new != A3_Init and A3_new_last is not None:
                print("2圈")
                A3_Init = A3_new_last
                A3_new_last = A3_new
                A123_flag = True
            else:
                # 检测到新颜色
                A3_new_last = A3_new
                if A3_init_last_center is not None and rotation is None:
                    A3_init_missing_count += 1

                    if A3_init_missing_count >= 3:
                        roi_center_x = calculate_roi_center(roi_B3)[0]
                        if A3_init_last_center[0] > (roi_center_x + 15):
                            rotation = 0
                            A3_init_missing_count = 0
                            print(f"顺时针")
                        elif A3_init_last_center[0] < (roi_center_x - 15):
                            rotation = 1
                            A3_init_missing_count = 0
                            print(f"逆时针")
                        if clock is None:
                            clock = rotation
                        else:
                            rotation = clock
            if A123_flag and rotation is not None:
                print("A3颜色变化")

                all_colors = {0, 1, 2}
                remaining = list(all_colors - {A3_Init, A3_new})
                if len(remaining) != 1:
                    if A3_center_new != None:
                        send_color(A3_new, A3_center_new, roi_B3)
                    continue
                other_color = remaining[0]
                if rotation == 0:
                    # 顺时针：旧 A3 到 A1，新颜色在 A3，剩下的是 A2
                    A1 = A3_Init
                    A2 = other_color
                    A3 = A3_new
                    print(f"顺时针")
                else:
                    # 逆时针：旧 A3 到 A2，新颜色在 A3，剩下的是 A1
                    A1 = other_color
                    A2 = A3_Init
                    A3 = A3_new
                    print(f"逆时针")

                A = [A1, A2, A3]
                A_all = A

                print(f"A1颜色{A1}, A2颜色{A2}, A3颜色{A3}, tar{target_color}")

                for i in range(3):
                    if A[i] == target_color:
                        print(f"目标颜色位置A{i+1}")

                send_AAA(A_all, rotation)
                time.sleep(0.1)
                A123_flag = False
        if A3_center_new != None:
            #send_color(A3_new,A3_center_new,roi_B3)
            #A3_predict_send_count = 9
            send_color(A3_new, A3_center_new, roi_B3)
            #send_A3_and_record(A3_Init, A3_center_new)
        #   记录最后三次发送的数据
        # elif A3_center_new is None and rotation is None:
        #     if len(A3_send_center_history) >= 3 and A3_last_send_color is not None and A3_predict_send_count < 3:
        #         p1 = A3_send_center_history[0]  # 最后三次里的第一次
        #         p2 = A3_send_center_history[1]  # 最后三次里的第二次
        #         p3 = A3_send_center_history[2]  # 最后三次里的第三次，也就是最后一次
        #         if abs(p3[0]) < 10 and abs(p3[1]) < 10:
        #             A3_predict_send_count = 5
        #             continue
        #         print("预测")
        #         dx1 = p2[0] - p1[0] 
        #         dy1 = p2[1] - p1[1]

        #         dx2 = p3[0] - p2[0]
        #         dy2 = p3[1] - p2[1]

        #         avg_dx = (dx1 + dx2) / 2.0
        #         avg_dy = (dy1 + dy2) / 2.0

        #         predict_center = (
        #             int(p3[0] + avg_dx * (A3_predict_send_count + 1)),
        #             int(p3[1] + avg_dy * (A3_predict_send_count + 1))
        #         )

        #         send_color(A3_last_send_color, predict_center, roi_B3)
        #         A3_predict_send_count += 1
        if is_ok == 0xAA:#确认到达位置进行下一步
                break
        if debug and img is not None:
            cv2.imshow("Result", img)
            cv2.waitKey(1)
    return img
ord_center_stable_state_map = defaultdict(lambda: {
    "last_center": None,
    "stable_count": 0,
})
def ord_center_stable_jud(key, center, confirm_count=2, max_move_dist=10):
    state = ord_center_stable_state_map[key]

    if center is None:
        state["last_center"] = None
        state["stable_count"] = 0
        return False

    if state["last_center"] is None:
        state["last_center"] = center
        state["stable_count"] = 1
        return False

    dx = float(center[0]) - float(state["last_center"][0])
    dy = float(center[1]) - float(state["last_center"][1])
    move_dist = (dx * dx + dy * dy) ** 0.5

    if move_dist <= max_move_dist:
        state["stable_count"] += 1
    else:
        state["stable_count"] = 1

    state["last_center"] = center

    return state["stable_count"] >= confirm_count


circle_center_history = []
circle_filter_window = 5
ord_count = 0

try:
    time.sleep(1)
    bytes_start = b'\xAA\x5A\x7F'
    for i in range(15):
        bytes_start += b'\x11'
    bytes_start += b'\xBB'
    ser.write(bytes_start)
    #ser.write(bytes_start)
    data_last = data_text
    print("开始")
    img = None
    while True:
        #
        data = REV_data()
        if data is not None:
            data_last = data
            print(f"收到{data}")
        if data_last:
            if data_last == 0xA1:#等待转盘颜色变化，并确认所有颜色位置
                circle_params['min_radius'] = 40   #颜色圆的阈值s
                circle_params['max_radius'] = 87
                #circle_params['min_radius'] = 59
                #circle_params['max_radius'] = 67
                A3_init_last_center = None
                A_all = None
                img = task_1(A_order[0])
                data_last = 0xA1 - 1
                #data_last = 0xF1
                ord_center_stable_jud("ord3", None)
                #print(bytes_content)
            if data_last == 0xA0:#一直发送A3坐标偏移量
                ord1_color, ord1_cente_new,img = detect_color_only_or_all(roi_C1, True)
                print(f"ord1颜色{ord1_color},目标{A_order[0 + second_ring*3]}")
                if ord1_color == A_order[0 + second_ring*3] and ord1_cente_new is not None:
                    ord_count+=1
                    if ord_count >=3:
                        ord_count = 0
                        send_color(ord1_color, ord1_cente_new, roi_C1)
                #     if ord_center_stable_jud("ord1", ord1_cente_new):
                #         send_color(ord1_color, ord1_cente_new, roi_C1)
                # else:
                #     ord_center_stable_jud("ord1", None)
                    
                #print(bytes_content)
                #发送A3坐标偏移量,调完位置后直接根据前面的数据抓
                #continue
            if data_last == 0xB1:#等待转盘颜色变化，然后夹第二个
                # if clock == 0:#顺时针
                #     A_all = [A_all[2], A_all[0], A_all[1]]#A_all会随着第二圈更新  A_all现在就在外面
                # else:#逆时针
                #     A_all = [A_all[1], A_all[2], A_all[0]]
                data_last = 0xB0
                ord_center_stable_jud("ord1", None)
            if data_last == 0xB0:#夹第二个
                ord2_color, ord2_cente_new,img = detect_color_only_or_all(roi_C1,True)
                print(f"ord2颜色{ord2_color},目标{A_order[1 + second_ring*3]}")
                if ord2_color == A_order[1 + second_ring*3] and ord2_cente_new is not None:
                    ord_count+=1
                    if ord_count >=3:
                        ord_count = 0
                        send_color(ord2_color, ord2_cente_new, roi_C1)
                #     if ord_center_stable_jud("ord2", ord2_cente_new):
                #         send_color(ord2_color, ord2_cente_new, roi_C1)
                # else:
                #     ord_center_stable_jud("ord2", None)
                #print(bytes_content)
                #发送A3坐标偏移量,调完位置后直接根据前面的数据抓
                #continue
            if data_last == 0xB2:#夹第三个
                ord_center_stable_jud("ord2", None)
                data_last = 0xB3
            if data_last == 0xB3:#夹第三个
                ord3_color, ord3_cente_new,img = detect_color_only_or_all(roi_C1,True)
                print(f"ord3颜色{ord3_color},目标{A_order[2 + second_ring*3]}")
                if ord3_color == A_order[2 + second_ring*3]and ord3_cente_new is not None:
                    ord_count+=1
                    if ord_count >=3:
                        ord_count = 0
                        send_color(ord3_color, ord3_cente_new, roi_C1)
                #     if ord_center_stable_jud("ord3", ord3_cente_new):
                #         send_color(ord3_color, ord3_cente_new, roi_C1)
                # else:
                #     ord_center_stable_jud("ord3", None)

            if data_last == 0xC1:#圆环
                second_ring = 1#第二个圈的标志位
                circle_params_C2['min_radius'] = 32
                circle_params_C2['max_radius'] = 34
                roi_key = tuple(roi_C2_big)#将roi_key作为一个名字
                circle_center_history_map[roi_key].clear()
                circle_color_history_map[roi_key].clear()
                data_last = 0xC2
            if data_last == 0xC2:
                circle_color, circle_cente_new,line_angle,img = detect_C2(roi_C2_big)
                #if circle_color == 1:
                #circle_color = 1
                if circle_cente_new != None:
                    if circle_color == 0:
                        circle_cente_new = (240,188)
                        circle_color = 1#下位机的问题
                    if circle_color == 2:
                        circle_cente_new = (430,188)
                        circle_color = 1
                    send_color(circle_color,circle_cente_new,roi_C2,line_angle)
                #continue
            if data_last == 0xC3:
                circle_params['min_radius'] = 37
                circle_params['max_radius'] = 55
                circle_center_history = []
                data_last = 0xC4
            if data_last == 0xC4:
                circle_color,circle_cente_new,img = detect_color_only_or_all(roi_C2,True,guard_enable = False,line_enable=True)
                #circle_color, circle_cente_new,img = detect_C2(roi_C2_big,isnot_color_center=False)
                line_roi_h1 = int(480 * 0.45)
                line_roi_h2 = int(480 * 0.75)
                line_roi_x1 = int(640 * 0.2)
                line_roi_x2 = int(640 * 0.8)
                
                line_roi_img = img[line_roi_h1:line_roi_h2, line_roi_x1:line_roi_x2]
                line_angle = detect_horizontal_line_angle(line_roi_img, img, line_roi_x1, line_roi_h1)#直线检测
                if circle_color == 0:
                    circle_cente_new = (240,188)
                    circle_color = 1#下位机的问题
                    send_color(circle_color,circle_cente_new,roi_C2)
                elif circle_color == 2:
                    circle_cente_new = (430,188)
                    circle_color = 1
                    send_color(circle_color,circle_cente_new,roi_C2)
                elif circle_cente_new != None:
                    circle_center_history.append((float(circle_cente_new[0]), float(circle_cente_new[1])))
                    if len(circle_center_history) > circle_filter_window:
                        circle_center_history.pop(0)
                    filtered_cx = sum(c[0] for c in circle_center_history) / len(circle_center_history)
                    filtered_cy = sum(c[1] for c in circle_center_history) / len(circle_center_history)
                    circle_cente_filtered = (int(filtered_cx), int(filtered_cy))
                    send_color(circle_color,circle_cente_filtered,roi_C2,line_angle)
            
            if debug and img is not None:
                cv2.imshow("Result", img)
                cv2.waitKey(1)
except KeyboardInterrupt:
    ser.close()
    cap.release()
    cv2.destroyAllWindows()
    print("退出完成！")


            

                
            
              
