import serial
from ast import arg
import cv2
import numpy as np
import time 
from struct import pack
from collections import defaultdict


#串口初始化
ser = serial.Serial(
    port="/dev/ttyAMA0", 
    baudrate = 9600,  
    bytesize = serial.EIGHTBITS,     # 数据位为8
    stopbits = serial.STOPBITS_ONE,  # 停止位为1
    parity   = serial.PARITY_NONE,   # 校验位为None 
    timeout  = 0.1
)

cap = cv2.VideoCapture("/dev/video0")
# 检查摄像头是否打开
if not cap.isOpened():
    print("打开摄像头失败！")
    exit()

# 用户配置参数
lower_red1 = np.array([0, 77, 93])
upper_red1 = np.array([2, 255, 255])
lower_red2 = np.array([141, 95, 0])
upper_red2 = np.array([179, 255, 255])
lower_green = np.array([66, 143, 33])
upper_green = np.array([90, 255, 255])
lower_blue = np.array([100, 150, 51])
upper_blue = np.array([122, 255, 255])

roi_A3 = (205, 295, 180, 170)   # 正下方A3    c1
roi_A1 = (0,0,200,100)  # 左上角A1
roi_A2 = (400, 0, 170,160) # 右上角A2

roi_C1= (200,150,190,180)
center_C1 = (295,250)

roi_B3 = (220,120,200, 140)   # 正上方A3    c1
roi_B1 = (150,300,160,160)  # 左下角A1
roi_B2 = (330, 300, 160,160) # 右下角A2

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
debug = True


#计算ROI区域中心坐标
def calculate_roi_center(roi_area):
    x, y, w, h = roi_area
    return (x + w // 2, y + h // 2)
#检测圆和颜色，再将其合并，选取最大的色块 待颜色与位置准确后，再发送数据
def run_wukuaiyuanxin_1(detection_area,is_circle :bool):
    global cap, last_radius, last_color_code
    ret, img = cap.read()
    if not ret:
        print("无法读取摄像头帧")
        time.sleep(0.01)  # 防止CPU占用过高
        return None,None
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

    #颜色检测
    red_mask1 = cv2.inRange(hsv_img, lower_red1, upper_red1)
    red_mask2 = cv2.inRange(hsv_img, lower_red2, upper_red2)
    red_mask = cv2.bitwise_or(red_mask1, red_mask2)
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
        circle_params = {'min_radius': 25, 'max_radius': 65, 'param1': 25, 'param2': 15}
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
            for i in circles[0, :]:
                center = (i[0] + x, i[1] + y)#转为原图的坐标
                radius = i[2]#圆的半径
                last_radius = radius  # 保存半径值
                
                mask = np.zeros_like(gray)#NumPy 函数，创建一个与输入数组形状相同的全零数组
                cv2.circle(mask, (i[0], i[1]), radius, 255, -1)#在一个空白的图上画圆

                 # 计算颜色区域面积
                red_area = cv2.countNonZero(cv2.bitwise_and(red_mask, mask))#cv2.bitwise_and保留 两者重叠的部分  cv2.countNonZero 统计数组中 非零像素的个数
                green_area = cv2.countNonZero(cv2.bitwise_and(green_mask, mask))
                blue_area = cv2.countNonZero(cv2.bitwise_and(blue_mask, mask))

                 # 确定主颜色
                max_area = max(red_area, green_area, blue_area)
                if max_area == red_area:
                    color_code = 0
                    target_mask = red_mask
                elif max_area == green_area:
                    color_code = 1
                    target_mask = green_mask
                else:
                    color_code = 2
                    target_mask = blue_mask
                
                last_color_code = color_code  # 保存颜色代码
                #formatted_data = f"{center[0]:04}{center[1]:04}{color_code}{radius:01}"#center[0]:04 4位数字，不足补0
                if debug:
                    #print(f"发送的物块圆心: {center} 颜色: {color_code}")
                    cv2.circle(img, (i[0] + x, i[1] + y), radius, 255, 2)
                    cv2.circle(img, center, 3, (0, 0, 255), -1)  # 红色实心小圆点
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
                        #cv2.waitKey(50)
                        #cv2.waitKey(100)
                return color_code,center,img
        else:
            print("无法检测到圆")
            return None,None,None
    else:
        red_area = cv2.countNonZero(red_mask)
        green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)

        # 确定主颜色
        color_code = 4
        max_area = max(red_area, green_area, blue_area)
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
            print("无法检测到圆")
            print("无法检测到颜色")
            return None,None,None

#循环到检测成功，is_only:是否只检测颜色，不检测圆
def detect_color_only_or_all(detection_area, is_circle :bool, single_timeout_ms=200):
    first_center = None
    color_history = []
    stable_count = 0
    stability_settings = {
        'max_pixel_move': 10,#中心点的距离稳定
        'color_stable_threshold': 15,#颜色识别稳定的次数
        'center_stable_threshold': 7,#中心识别稳定的次数
        'color_confidence': 0.7
    }
    while True:
        current_time = cv2.getTickCount()
        if is_circle is False:
            current_color,_,img = run_wukuaiyuanxin_1(detection_area,False)
            if current_color is None:
                continue
            color_history.append(current_color)
            if len(color_history) >= stability_settings['color_stable_threshold']:
                color_counter = defaultdict(int)
                for color in color_history:
                    color_counter[color] += 1
                
                most_common_color = max(color_counter.items(), key=lambda x: x[1])[0]
                confidence = color_counter[most_common_color] / len(color_history)
                
                if confidence >= stability_settings['color_confidence']:
                    final_color = most_common_color
                    print(f"颜色识别稳定: {most_common_color} (置信度: {confidence:.2f})")
                    return final_color,None,img
        else:
            current_color, current_center ,img= run_wukuaiyuanxin_1(detection_area,True)
            #print(f"颜色稳定判断{current_color}")
            #print(f"圆心稳定判断{current_center}")
            if current_color is None or current_center is None:
                continue
            color_history.append(current_color)
            if first_center is None:
                first_center = current_center
                stable_count = 1
            else:
                dx = int(current_center[0]) - int(first_center[0])
                dy = int(current_center[1]) - int(first_center[1])
                distance = np.sqrt(dx**2 + dy**2)
                if distance < stability_settings['max_pixel_move']:
                    stable_count += 1
                else:
                    stable_count = 1
                    first_center = current_center
                    color_history = []
                    print(f"清除颜色历史记录{color_history}")
            if len(color_history) >= stability_settings['center_stable_threshold']:
                color_counter = defaultdict(int)
                for color in color_history:
                    color_counter[color] += 1
                
                most_common_color = max(color_counter.items(), key=lambda x: x[1])[0]
                confidence = color_counter[most_common_color] / len(color_history)
                
                if confidence >= stability_settings['color_confidence']:
                    final_color = most_common_color
                    print(f"颜色识别稳定: {most_common_color} (置信度: {confidence:.2f})")
                    print(f"圆心稳定判断{current_center}")
                    #formatted_data = f"{current_center[0]:04}{current_center[1]:04}{final_color}{last_radius:01}"
                    return final_color, current_center,img

#检测圆盘每个颜色所处的位置
def detect_A1_A2_A3():
    # 检测A1和A2，直到成功为止
    A1,_,_ = detect_color_only_or_all(roi_A1,False)
    time.sleep(0.1)
    A2,_,_ = detect_color_only_or_all(roi_A2,False)
     # 如果颜色相同则重新检测一次
    if A1 == A2:
        print("两个区域颜色相同，重新检测...")
        time.sleep(0.2)
        A1,_,_ = detect_color_only_or_all(roi_A1,False)
        time.sleep(0.1)
        A2,_,_ = detect_color_only_or_all(roi_A2,False)
    
     # 通过排除法计算A3
    all_colors = {0,1,2}
    detected_colors = {A1, A2}
    remaining_colors = all_colors - detected_colors
    A3 = remaining_colors.pop() if len(remaining_colors) == 1 else None#.pop()移除并返回集合中的一个元素
    
    return A1, A2, A3

def send_color(color_new,center_new,roi):
    center = calculate_roi_center(roi)
    dx = int(center_new[0]) - int(center[0])
    dy = int(center_new[1]) - int(center[1])
    difference_center = (dx, dy)
    color = [[0, 0], [0, 0], [0, 0]]
    color[color_new] = difference_center
    bytes_content = b'\xAA'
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

def task_1(target_color):
    A3_Init,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
    send_color(A3_Init,A3_center_new,roi_A3)
    #发位置，等待A3颜色变化
    print(f"发送A3颜色{A3_Init}中心{A3_center_new}")

    A3_new,_,img = detect_color_only_or_all(roi_A3,False)
    if A3_Init != A3_new:
        print("A3颜色变化")
    else:
        print("A3颜色未变化")
        while True:
            A3_new,_,img = detect_color_only_or_all(roi_A3,False)
            if A3_new != A3_Init and A3_new != None:
                print(f"A3_new颜色{A3_new}")
                break 
    A1, A2, A3 = detect_A1_A2_A3()
    if A3_Init == A1:
            rotation = 0 #顺时针
            print(f"顺时针")
    else:
            rotation = 1 #逆时针
            print(f"逆时针")
    A = [A1,A2,A3]
    print(f"A1颜色{A1},tar{target_color}")
    for i in range(3):
        if A[i] == target_color:
            print(f"目标颜色位置A{i+1}")
            return A, i, rotation,img
    return None, None, None,None

data = None
data_last = None
data_text = 0xC1
clock = 0#默认顺时针
A_all = None#A1,A2,A3
A_order = [0,1,2]
def REV_data():
    data = ser.read(1)
    if len(data) == 0:
        return None
    #data = data.decode()
    print("data")
    data_int = int.from_bytes(data, byteorder='big')
    print(hex(data_int))
    if data_int == 0xA1 or data_int == 0xB1 or data_int == 0xC1:
        data_last = data_int
        print(f"ok{data_int}")
        return data_int
    else:
        return None
try:
    time.sleep(3)
    data_last = data_text
    while True:
        #
        #data = REV_data()
        if data is not None:
            data_last = data
        if data_last:
            bytes_content = b'\xAA'
            if data == 0xA1:#等待转盘颜色变化，并确认所有颜色位置
                A_all, A_target,clock,img = task_1(A_order[0])
                data = 0xA1 - 1
                #发送总体数据A
                bytes_content += b'\xA1'
                bytes_content += pack("<h",int(A_all[0]))
                bytes_content += pack("<h",int(A_all[1]))
                bytes_content += pack("<h",int(A_all[2]))
                bytes_content += pack("<h",int(clock))
                bytes_content += b'\xBB'
                ser.write(bytes_content)
                #print(bytes_content)
            if data == 0xA0:#一直发送A3坐标偏移量
                color = [[0, 0], [0, 0], [0, 0]]
                ord1_color, ord1_cente_new,img = detect_color_only_or_all(roi_C1, True)
                print(f"ord1颜色{ord1_color},中心{ord1_cente_new}")
                dx = int(ord1_cente_new[0]) - int(center_C1[0])
                dy = int(ord1_cente_new[1]) - int(center_C1[1])
                ord1_difference_center = (dx, dy)
                color[ord1_color] = ord1_difference_center    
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
                #print(bytes_content)
                #发送A3坐标偏移量,调完位置后直接根据前面的数据抓
                #continue
            if data == 0xB1:#等待转盘颜色变化，然后夹第二个
                if clock == 0:#顺时针
                    A_all = [A_all[2], A_all[0], A_all[1]]
                else:#逆时针
                    A_all = [A_all[1], A_all[2], A_all[0]]
                data = 0xB1 - 1
                for i in A_all:
                    if i == A_order[1]:
                        order2_location = i
                    if i == A_order[2]:
                        order3_location = i
            if data == 0xB0:#夹第二个
                color = [[0, 0], [0, 0], [0, 0]]
                ord2_color, ord2_cente_new,img = detect_color_only_or_all(roi_C1,True)
                print(f"ord2颜色{ord2_color},中心{ord2_cente_new}")
                if ord2_color == A_ord[1]:
                    dx = int(ord2_cente_new[0]) - int(center_C1[0])
                    dy = int(ord2_cente_new[1]) - int(center_C1[1])
                    ord2_difference_center = (dx, dy)
                    color[ord2_color] = ord2_difference_center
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
                #print(bytes_content)
                #发送A3坐标偏移量,调完位置后直接根据前面的数据抓
                #continue
            if data == 0xB2:#夹第三个
                color = [[0, 0], [0, 0], [0, 0]]
                ord2_color, ord2_cente_new,img = detect_color_only_or_all(roi_C1,True)
                print(f"ord2颜色{ord2_color},中心{ord2_cente_new}")
                if ord2_color == A_ord[2]:
                    dx = int(ord2_cente_new[0]) - int(center_C1[0])
                    dy = int(ord2_cente_new[1]) - int(center_C1[1])
                    ord2_difference_center = (dx, dy)
                    color[ord2_color] = ord2_difference_center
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
            if data == 0xC1:#圆环
                circle_color, circle_cente_new,img = detect_color_only_or_all(roi_C1,True)
                color = [[0, 0], [0, 0], [0, 0]]
                dx = int(circle_cente_new[0]) - int(center_C1[0])
                dy = int(circle_cente_new[1]) - int(center_C1[1])
                circle_difference_center = (dx, dy)
                color[circle_color] = circle_difference_center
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
                #continue
            if debug and img is not None:
                cv2.imshow("Result", img)
                cv2.waitKey(100)
except KeyboardInterrupt:
    ser.close()
    cap.release()
    cv2.destroyAllWindows()
    print("退出完成！")


            

                
            
              
