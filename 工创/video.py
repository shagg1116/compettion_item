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
lower_green = np.array([54, 130, 0])
upper_green = np.array([67, 223, 255])
# lower_green = np.array([54, 46, 94])
# upper_green = np.array([67, 255, 179])
lower_blue = np.array([100, 150, 51])
upper_blue = np.array([122, 255, 255])

lower_red1_circle = np.array([0, 24, 131])
upper_red1_circle = np.array([22, 80, 255])
lower_red2_circle = np.array([134, 18, 100])
upper_red2_circle = np.array([179, 124, 255])
lower_green_circle = np.array([55, 130, 0])
upper_green_circle = np.array([65, 223, 255])
lower_blue_circle = np.array([95, 22, 82])
upper_blue_circle = np.array([119, 255, 255])

roi_A3 = (180, 130, 290, 290)   # 正下方A3    c1
roi_A1 = (0,0,200,100)  # 左上角A1
roi_A2 = (400, 0, 180,120) # 右上角A2
roi_C1= (210,110,270,260)
roi_C2_big= (239,63,210,220)    #+是向左边   第二个+是向上
roi_C2= (239,83,210,200)    #+是向左边   第二个+是向上
center_C1 = (295,240)

roi_B3 = (200, 210, 250, 230)   # 正上方A3    c1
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

circle_params = {'min_radius': 60, 'max_radius': 65, 'param1': 25, 'param2': 15}


#计算ROI区域中心坐标
def calculate_roi_center(roi_area):
    x, y, w, h = roi_area
    return (x + w // 2, y + h // 2)
#检测圆和颜色，再将其合并，选取最大的色块 待颜色与位置准确后，再发送数据
def run_wukuaiyuanxin_1(detection_area,is_circle :bool ,is_circcle_in_color = True):
    global cap, last_radius, last_color_code
    global circle_params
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
                #print(f"半径: {radius}")
                               
                
                mask = np.zeros_like(gray)#NumPy 函数，创建一个与输入数组形状相同的全零数组
                cv2.circle(mask, (i[0], i[1]), radius, 255, -1)#在一个空白的图上画圆

                 # 计算颜色区域面积
                red_area = cv2.countNonZero(cv2.bitwise_and(red_mask, mask))#cv2.bitwise_and保留 两者重叠的部分  cv2.countNonZero 统计数组中 非零像素的个数
                green_area = cv2.countNonZero(cv2.bitwise_and(green_mask, mask))
                blue_area = cv2.countNonZero(cv2.bitwise_and(blue_mask, mask))

                 # 确定主颜色
                max_area = max(red_area, green_area, blue_area)
                #print(f"red_area: {red_area}, green_area: {green_area}, blue_area: {blue_area}")
                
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
                 # 找色块轮廓，获取最大外接矩形
                contours, _ = cv2.findContours(target_mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
                in_rect = False
                if contours:
                    # 取面积最大的色块
                    max_contour = max(contours, key=cv2.contourArea)
                    bx, by, bw, bh = cv2.boundingRect(max_contour)
                    # 转为原图坐标
                    rect_x = x + bx
                    rect_y = y + by
                    rect_w = bw
                    rect_h = bh
                    in_rect = (bx <= i[0] <= bx + bw) and (by <= i[1] <= by + bh)
                if not in_rect and is_circcle_in_color:
                    # 圆心不在色块内，返回None
                    if debug:
                        #print(f"发送的物块圆心: {center} 颜色: {color_code}")
                        cv2.circle(img, (i[0] + x, i[1] + y), radius, 255, 2)
                        cv2.circle(img, center, 3, (0, 0, 255), -1)  # 红色实心小圆点
                    print(f"圆心不在色块内")
                    if idx == 0 and total_circles > 1:
                        continue
                    # 不是最后一个，跳过当前，继续循环下一个圆
                    return None, None, img
                #formatted_data = f"{center[0]:04}{center[1]:04}{color_code}{radius:01}"#center[0]:04 4位数字，不足补0
                if debug:
                    #print(f"发送的物块圆心: {center} 颜色: {color_code}")
                    cv2.circle(img, (i[0] + x, i[1] + y), radius, 255, 2)
                    cv2.circle(img, center, 3, (0, 0, 255), -1)  # 红色实心小圆点
                   
                    # ========= 在原图框出颜色 =========
                    name, color_rgb = color_info[color_code]
                    if contours:
                        cv2.rectangle(img, (rect_x, rect_y), (rect_x + rect_w, rect_y + rect_h), color_rgb, 2)
                    #cv2.imshow("Result", img)
                    #cv2.waitKey(50)
                    #cv2.waitKey(100)
                return color_code,center,img
        else:
            #print("无法检测到圆")
            return None,None,img
    else:
        red_area = cv2.countNonZero(red_mask)
        green_area = cv2.countNonZero(green_mask)
        blue_area = cv2.countNonZero(blue_mask)

        # 确定主颜色
        color_code = 4
        max_area = max(red_area, green_area, blue_area)
        if max_area < 100:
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
def run_wukuaiyuanxin_2(detection_area):
    global cap, last_radius, last_color_code
    global circle_params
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
        return None,None,img
circle_params_C2 = {'min_radius': 32, 'max_radius': 34, 'param1': 25, 'param2': 15}
def run_circle_only(detection_area,is_circle = True):
    global cap, last_radius, last_color_code
    global circle_params_C2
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
        if max_area == red_area and red_area > 100:
            color_code = 0
            target_mask = red_mask
            return color_code,center,img
        # elif max_area == green_area:
        #     color_code = 1
        #     target_mask = green_mask
        elif max_area == blue_area and blue_area > 100:
            color_code = 2
            target_mask = blue_mask
            return color_code,center,img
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
                return color_code, center, img
        else:
            #print("无法检测到圆")
            return None, None, img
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
            return color_code,center,img
        # elif max_area == green_area:
        #     color_code = 1
        #     target_mask = green_mask
        elif max_area == blue_area and blue_area > 100:
            color_code = 2
            target_mask = blue_mask
            return color_code,center,img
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

            return color_code, center, img
        else:
            return None, None, img



#循环到检测成功，is_only:是否只检测颜色，不检测圆
last_center = (0,0)
last_distance = None

#is_circcle 选择颜色识别还是圆环
#is_timeout:颜色识别不到是否开启A3圆环检测
#single_timeout_ms:超时时间
#is_circcle_in_color:是否要判断圆心是否在色块内
def detect_color_only_or_all(detection_area, is_circle :bool, is_timeout = False, single_timeout_ms=500 ,is_circcle_in_color = True,is_ALL_Timeout=False):
    global last_center  # 新增这一行，声明使用全局变量
    global last_distance
    first_center = None
    color_history = []
    stable_count = 0
    last_detection_time = None#上次检测的时间
    error_count = 0 #为了减少打印次数设计的
    timeout_count = 0 #在识别不到颜色时，识别A3的次数
    distance_err = 0
    stability_settings = {
        'max_pixel_move': 9,#中心点的距离稳定
        'color_stable_threshold': 4,#颜色识别稳定的次数
        'center_stable_threshold': 4,#中心识别稳定的次数
        'color_confidence': 0.7
    }
    All_Timeout = 150
    start_time = cv2.getTickCount()
    while True:
        current_time = cv2.getTickCount()
        if is_circle is False:
            current_color,_,img = run_wukuaiyuanxin_1(detection_area,False)
            if current_color is None:
                if is_ALL_Timeout: #总运行时长的退出
                    elapsed_time = (current_time - start_time) / cv2.getTickFrequency() * 1000  # 毫秒
                    if elapsed_time >= All_Timeout:
                        return None,None,img
                if last_detection_time is None:#识别不到颜色校准
                    last_detection_time = cv2.getTickCount()
                if is_timeout and last_detection_time is not None:
                    elapsed_time = (current_time - last_detection_time) / cv2.getTickFrequency() * 1000  # 毫秒
                    if elapsed_time >= single_timeout_ms:
                        #A3_new,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
                        print("无法找到颜色")
                        #send_color(A3_new,A3_center_new,roi_B3)
                        timeout_count+=1
                        if timeout_count > 1:
                            timeout_count = 0
                            last_detection_time = current_time#重新开始识别颜色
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
            current_color, current_center ,img= run_wukuaiyuanxin_1(detection_area,True,is_circcle_in_color)
            #print(f"颜色稳定判断{current_color}")
            #print(f"圆心稳定判断{current_center}")
            # if current_center is not None:
            #     current_center = list(current_center)
            if current_color is None or current_center is None:
                error_count+=1
                if error_count > 3:
                    error_count = 0
                    #print("检测不到圆")
                    if debug:
                        cv2.imshow("Result", img)
                        cv2.waitKey(1)
                if is_timeout and last_detection_time is not None:#判断是否超时
                    elapsed_time = (current_time - last_detection_time) / cv2.getTickFrequency() * 1000  # 毫秒
                    if elapsed_time >= single_timeout_ms:#离上次检测时长的退出
                        print("识别超时")
                        return None,None,img
                        #bytes_stop = b'\xFF'
                        #ser.write(bytes_stop)
                if is_ALL_Timeout: #总运行时长的退出
                    elapsed_time = (current_time - start_time) / cv2.getTickFrequency() * 1000  # 毫秒
                    if elapsed_time >= All_Timeout:
                        print("识别超时2")
                        return None,None,img
                continue
            last_detection_time = current_time#记录上一次检测的时间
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
                    #print(f"清除颜色历史记录{color_history}")
            if len(color_history) >= stability_settings['center_stable_threshold']:
                color_counter = defaultdict(int)
                for color in color_history:
                    color_counter[color] += 1
                
                most_common_color = max(color_counter.items(), key=lambda x: x[1])[0]
                confidence = color_counter[most_common_color] / len(color_history)
                
                if confidence >= stability_settings['color_confidence']:
                    final_color = most_common_color
                    dx = int(current_center[0])     #防止稳定后跟着转盘走
                    dy = int(current_center[1])
                    distance = np.sqrt(dx**2 + dy**2)
                    #print(f"distance:{distance}")
                    if last_distance is None:
                        last_distance = distance
                    if abs(distance - last_distance) > 16:
                        distance_err += 1
                        if distance_err > 3:#无DEFBUG是2
                            distance_err = 0
                            last_distance = None
                        stable_count = 1
                        first_center = current_center
                        color_history = []
                        print("转盘走")
                        continue
                    else:
                        last_distance = distance
                    print(f"颜色识别稳定: {most_common_color} (置信度: {confidence:.2f})")
                    return final_color, current_center,img
def detect_C2(detection_area, is_circle :bool = True,isnot_color_center:bool = True):
    global last_center  # 新增这一行，声明使用全局变量
    global last_distance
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
            current_color, current_center ,img= run_circle_only(detection_area,isnot_color_center)
            if current_color == 0 or current_color == 2:
                return current_color, current_center,img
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
                continue
            last_detection_time = current_time#记录上一次检测的时间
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
                    #print(f"清除颜色历史记录{color_history}")
            if len(color_history) >= stability_settings['center_stable_threshold']:
                color_counter = defaultdict(int)
                for color in color_history:
                    color_counter[color] += 1
                
                most_common_color = max(color_counter.items(), key=lambda x: x[1])[0]
                confidence = color_counter[most_common_color] / len(color_history)
                
                if confidence >= stability_settings['color_confidence']:
                    final_color = most_common_color
                    dx = int(current_center[0])     #防止稳定后跟着转盘走
                    dy = int(current_center[1])
                    distance = np.sqrt(dx**2 + dy**2)
                    #print(f"distance:{distance}")
                    if last_distance is None:
                        last_distance = distance
                    if abs(distance - last_distance) > 20:
                        distance_err += 1
                        if distance_err > 3:
                            distance_err = 0
                            last_distance = None
                        stable_count = 1
                        first_center = current_center
                        color_history = []
                        print("转盘走")
                        continue
                    else:
                        last_distance = distance
                    print(f"颜色识别稳定: {most_common_color}")
                    return final_color, current_center,img

#检测圆盘每个颜色所处的位置
def detect_A1_A2_A3():
    # 检测A1和A2，直到成功为止
    while True:
        A1,_,_ = detect_color_only_or_all(roi_A1,False,True,20)
        A2,_,_ = detect_color_only_or_all(roi_A2,False,True,20)
        # 如果颜色相同则重新检测一次
        if A1 == A2:
            print("两个区域颜色相同，重新检测...")
            continue
        break
    
     # 通过排除法计算A3
    all_colors = {0,1,2}
    detected_colors = {A1, A2}
    remaining_colors = all_colors - detected_colors
    A3 = remaining_colors.pop() if len(remaining_colors) == 1 else None#.pop()移除并返回集合中的一个元素
    
    return A1, A2, A3
def send_color(color_new,center_new,roi):
    center = calculate_roi_center(roi)
    dx = int(center_new[0]) - int(center[0])#为了匹配下位机的坐标
    dy = int(center_new[1]) - int(center[1])
    difference_center = (dx - 1, dy)
    print(f"差值{difference_center}")
    color = [[0, 0], [0, 0], [0, 0]]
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
clock = 0#默认顺时针
A_all = None#A1,A2,A3
A_order = [0,1,2,0,1,2]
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
def task_1(target_color):
    global A_all
    target_color = target_color-1#匹配我的颜色
    A123_flag = True
    is_ok = None
    print(f"检测1")
    A3_Init,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
    send_color(A3_Init,A3_center_new,roi_B3)
    A3_Init_2,A3_center_new,img = detect_color_only_or_all(roi_A3,True)
    send_color(A3_Init_2,A3_center_new,roi_B3)
    if A3_Init != A3_Init_2:
        A3_Init = A3_Init_2
    #发位置，等待A3颜色变化
    print(f"发送A3颜色{A3_Init}中心{A3_center_new}")
    while True:
        data_temp = REV_data()
        if data_temp == 0xAA:
            is_ok = 0xAA
        A3_new,A3_center_new,img = detect_color_only_or_all(roi_A3,True,True,25,is_ALL_Timeout=True)#开启了超时发送FF
        if A3_new != None:
            A1tiA3_count = 0
            if A3_Init != A3_new:
                print("A3颜色变化")
                if A123_flag:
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
                    A_all = A
                    A_target = i
                    time.sleep(0.1)
                    send_AAA(A_all,rotation)
                    time.sleep(0.1)
                    A123_flag = False
                if is_ok == 0xAA:#确认到达位置进行下一步
                    break
            else:
                #print("A3颜色未变化")
                print(f"A3_new颜色{A3_new}")
            send_color(A3_new,A3_center_new,roi_B3)
        if A123_flag == False:
            if is_ok == 0xAA:#确认到达位置进行下一步
                    break
        if debug and img is not None:
            cv2.imshow("Result", img)
            cv2.waitKey(1)
    return img

circle_center_history = []
circle_filter_window = 5
try:
    time.sleep(2)
    bytes_start = b'\xAA\x5A\x7F'
    for i in range(15):
        bytes_start += b'\x00'
    bytes_start += b'\xBB'
    ser.write(bytes_start)
    # A_all = [1,2,3]
    # send_AAA(A_all,0)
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
                circle_params['min_radius'] = 64
                circle_params['max_radius'] = 65
                last_distance = None
                img = task_1(A_order[0])
                data_last = 0xA1 - 1
                #data_last = 0xF1
                last_distance = None
                #print(bytes_content)
            if data_last == 0xA0:#一直发送A3坐标偏移量
                ord1_color, ord1_cente_new,img = detect_color_only_or_all(roi_C1, True,is_circcle_in_color = False,is_ALL_Timeout=True)
                print(f"ord1颜色{ord1_color},目标{A_order[0 + second_ring*3]}")
                if ord1_color == A_order[0 + second_ring*3]:
                    send_color(ord1_color,ord1_cente_new,roi_C1)
                #print(bytes_content)
                #发送A3坐标偏移量,调完位置后直接根据前面的数据抓
                #continue
            if data_last == 0xB1:#等待转盘颜色变化，然后夹第二个
                if clock == 0:#顺时针
                    A_all = [A_all[2], A_all[0], A_all[1]]#A_all会随着第二圈更新  A_all现在就在外面
                else:#逆时针
                    A_all = [A_all[1], A_all[2], A_all[0]]
                data_last = 0xB0
                last_distance = None
                #for i in A_all:
                #    if i == A_order[1 + second_ring*2]:
                #        order2_location = i
                #    if i == A_order[2 + second_ring*2]:
                #        order3_location = i
            if data_last == 0xB0:#夹第二个
                ord2_color, ord2_cente_new,img = detect_color_only_or_all(roi_C1,True,is_circcle_in_color = False,is_ALL_Timeout=True)
                if ord2_color == A_order[1 + second_ring*3]:
                    send_color(ord2_color,ord2_cente_new,roi_C1)
                    print(f"ord2颜色{ord2_color},目标{A_order[1 + second_ring*3]}")
                #print(bytes_content)
                #发送A3坐标偏移量,调完位置后直接根据前面的数据抓
                #continue
            if data_last == 0xB2:#夹第三个
                last_distance = None
                data_last = 0xB3
            if data_last == 0xB3:#夹第三个
                ord3_color, ord3_cente_new,img = detect_color_only_or_all(roi_C1,True,is_circcle_in_color = False,is_ALL_Timeout=True)
                if ord3_color == A_order[2 + second_ring*3]:
                    send_color(ord3_color,ord3_cente_new,roi_C1)
                    print(f"ord3颜色{ord3_color},目标{A_order[2 + second_ring*3]}")

            if data_last == 0xC1:#圆环
                second_ring = 1#第二个圈的标志位
                circle_params_C2['min_radius'] = 32
                circle_params_C2['max_radius'] = 34
                last_distance = None
                data_last = 0xC2
            if data_last == 0xC2:
                circle_color, circle_cente_new,img = detect_C2(roi_C2_big)
                #if circle_color == 1:
                #circle_color = 1
                if circle_color == 0:
                    circle_cente_new = (240,188)
                    circle_color = 1#下位机的问题
                if circle_color == 2:
                    circle_cente_new = (430,188)
                    circle_color = 1
                send_color(circle_color,circle_cente_new,roi_C2)
                #continue
            if data_last == 0xC3:
                last_distance = None
                circle_params['min_radius'] = 62
                circle_params['max_radius'] = 64
                circle_center_history = []
                data_last = 0xC4
            if data_last == 0xC4:
                circle_color,circle_cente_new,img = detect_color_only_or_all(roi_C2,True,is_circcle_in_color = False)
                #circle_color, circle_cente_new,img = detect_C2(roi_C2_big,isnot_color_center=False)
                if circle_color == 0:
                    circle_cente_new = (240,188)
                    circle_color = 1#下位机的问题
                    send_color(circle_color,circle_cente_new,roi_C2)
                elif circle_color == 2:
                    circle_cente_new = (430,188)
                    circle_color = 1
                    send_color(circle_color,circle_cente_new,roi_C2)
                else:
                    circle_center_history.append((float(circle_cente_new[0]), float(circle_cente_new[1])))
                    if len(circle_center_history) > circle_filter_window:
                        circle_center_history.pop(0)
                    filtered_cx = sum(c[0] for c in circle_center_history) / len(circle_center_history)
                    filtered_cy = sum(c[1] for c in circle_center_history) / len(circle_center_history)
                    circle_cente_filtered = (int(filtered_cx), int(filtered_cy))
                    send_color(circle_color,circle_cente_filtered,roi_C2)
            
            if debug and img is not None:
                cv2.imshow("Result", img)
                cv2.waitKey(1)
except KeyboardInterrupt:
    ser.close()
    cap.release()
    cv2.destroyAllWindows()
    print("退出完成！")


            

                
            
              
