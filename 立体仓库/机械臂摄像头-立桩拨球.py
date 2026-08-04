import sensor
import time
from pyb import UART
import math


sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
#sensor.set_windowing([0,int(sensor.height()*0.2),int(sensor.width()),int(sensor.height()*0.6)])
sensor.skip_frames(time=2000)
#sensor.set_vflip(True)
#sensor.set_hmirror(True)
sensor.set_auto_gain(False)  # must be turned off for color tracking
sensor.set_auto_whitebal(False)  # must be turned off for color tracking
clock = time.clock()

uart = UART(3, 230400, timeout_char=1)
buf = ""

vh = sensor.height()
vw = sensor.width()



Task_flag = 2
is_Mute = 'S'


RED_or_BLUE = 'R'
threshold_index = 1  # 1 for red, 2 for blue

thresholds = [
    (43, 43, -19, -19, -19, -19),   # null
    (1, 100, 32, 127, -18, 76),     # red
#     (1, 100, -20, 16, -128, -5),  # blue
    (1, 100, -20, 16, -128, -20),  # blue
#    (1, 100, 5, 127, -128, -5),  # blue
]



floor = [0,0,0]

rect = [
            #第一行区域（上部）
            [   (int(vw*0.05),int(vh*0.15),int(vw*0.30),int(vh*0.3)),                      #x,y,w,h
                (int(vw*0.42),int(vh*0.15),int(vw*0.25),int(vh*0.25)),
                (int(vw*0.7),int(vh*0.15),int(vw*0.3),int(vh*0.2))
            ],
            #第二行区域（中部）
            [   (int(vw*0.05),int(vh*0.45),int(vw*0.30),int(vh*0.3)),
                (int(vw*0.42),int(vh*0.4),int(vw*0.25),int(vh*0.25)),
                (int(vw*0.7),int(vh*0.35),int(vw*0.3),int(vh*0.25))
            ],
            #第三行区域（下部）
            [   (int(vw*0.05),int(vh*0.75),int(vw*0.30),int(vh*0.25)),
                (int(vw*0.42),int(vh*0.7),int(vw*0.25),int(vh*0.3)),
                (int(vw*0.7),int(vh*0.6),int(vw*0.3),int(vh*0.25))
            ]
        ]

rect_h = [
            (0,0,vw,int(vh*0.25)),                      #x,y,w,h
            (0,int(vh*0.25),vw,int(vh*0.35)),
            (0,int(vh*0.6),vw,int(vh*0.4))
        ]

rect_v = (int(vw*0.35),0,int(vw*0.3),vh)#图像中间30%的区域，从左侧35%到65%的位置

rect_lz_1 = (int(vw*0),int(vh*0),int(vw*0.15),int(vh*1))
rect_lz_2 = (int(vw*0.5),int(vh*0),int(vw*0.1),int(vh*1))

rect_lz_v = (int(vw*0.2),int(vh*0.2),int(vw*0.2),int(vh*0.7))

lz_flag = 0

while True:
    clock.tick()
    img = sensor.snapshot()

    if Task_flag == 1:#在32代码中先设置Task_flag为1，
        for blob in img.find_blobs(
            [thresholds[1]],
            roi = (int(vw*0.9),int(vh*0),int(vw*0.1),int(vh*1)),#设置一个位于图像右侧10%的垂直条带
            pixels_threshold=30, # 需要至少30个像素
            area_threshold=30,
            merge=True,
        ):
            #有几个色块就循环几次
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())

#            if blob.cx() > vw*0.9:
            img.draw_string(blob.cx(),blob.cy(), "Red", scale=1)
            if 'S' == is_Mute:
                uart.write("{r}")
            print("{r}")

        for blob in img.find_blobs(
            [thresholds[2]],
            roi = (int(vw*0.9),int(vh*0),int(vw*0.1),int(vh*1)),
            pixels_threshold=30,
            area_threshold=30,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())

#            if blob.cx() > vw*0.9:
            img.draw_string(blob.cx(),blob.cy(), "Blue", scale=1)
            if 'S' == is_Mute:
                uart.write("{b}")
            print("{b}")

        img.draw_rectangle((int(vw*0.9),int(vh*0),int(vw*0.1),int(vh*1)))

    if Task_flag == 5:
        for blob in img.find_blobs(
            [thresholds[1]],
            roi = (int(vw*0.5),int(vh*0.4),int(vw*0.5),int(vh*0.6)),#一个位于图像右下半部分的矩形区域
            pixels_threshold=20,
            area_threshold=20,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())

            if blob.cx() > vw*0.9 and blob.cy() > vh*0.4:
                img.draw_string(blob.cx(),blob.cy(), "Red", scale=1)
                if 'S' == is_Mute:
                    uart.write("{r}")
                print("{r}")

        for blob in img.find_blobs(
            [thresholds[2]],
            roi = (int(vw*0.5),int(vh*0.4),int(vw*0.5),int(vh*0.6)),
            pixels_threshold=20,
            area_threshold=20,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())

            if blob.cx() > vw*0.9 and blob.cy() > vh*0.4:
                img.draw_string(blob.cx(),blob.cy(), "Blue", scale=1)
                if 'S' == is_Mute:
                    uart.write("{b}")
                print("{b}")

    elif Task_flag == 2:
        for blob in img.find_blobs(
            [thresholds[threshold_index]],#红还是蓝，应该是根据下面的串口改
            pixels_threshold=15,#roi没有限制
            area_threshold=15,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())
            img.draw_string(blob.cx(),blob.cy(), f"({blob.cx()},{blob.cy()})", scale=1)
            #blob.cx() ：色块的水平中心坐标
            #rect_v图像中间30%的区域，从左侧35%到65%的位置
            #rect_h水平的三个位置
            for i in range(0,3):
                if blob.cx() > rect_v[0] and blob.cx() < (rect_v[0] + rect_v[2]) and blob.cy() > rect_h[i][1] and blob.cy() < (rect_h[i][1] + rect_h[i][3]):
                    if 'S' == is_Mute:
                        uart.write("{%d,%d}" % (i+1,blob.cx()))
                    print("{%d,%d}" % (i+1,blob.cx()))

        for i in range(0,3):
            img.draw_rectangle(rect_h[i])
        img.draw_rectangle(rect_v)

    elif Task_flag == 3:
        for blob in img.find_blobs(
            [thresholds[threshold_index]],
            pixels_threshold=15,
            area_threshold=15,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())
            img.draw_string(blob.cx(),blob.cy(), f"({blob.cx()},{blob.cy()})", scale=1)
            #一个位于图像左侧上方的矩形区域，覆盖从左侧20%到40%的宽度，从顶部20%到底部90%的高度
            if blob.cx() > rect_lz_v[0] and blob.cx() < (rect_lz_v[0] + rect_lz_v[2]) and blob.cy() > rect_lz_v[1] and blob.cy() < (rect_lz_v[1] + rect_lz_v[3]):
                if RED_or_BLUE == 'R':#threshold_index=RED_or_BLUE
                    if 'S' == is_Mute:
                        uart.write("{r}")
                    print("{r}")
                elif RED_or_BLUE == 'B':
                    if 'S' == is_Mute:
                        uart.write("{b}")
                    print("{b}")

        img.draw_rectangle(rect_lz_v)

#    elif Task_flag == 3:

#        lz_flag = 0

#        for blob in img.find_blobs(
#            [thresholds[threshold_index]],
#            roi=rect_lz_1,
#            pixels_threshold=1,
#            area_threshold=1,
#            merge=True,
#        ):
#            img.draw_rectangle(blob.rect())
#            img.draw_cross(blob.cx(), blob.cy())
##            print(blob.pixels(),blob.area())
#            lz_flag +=1
#            break

#        for blob in img.find_blobs(
#            [thresholds[threshold_index]],
#            roi=rect_lz_2,
#            pixels_threshold=1,
#            area_threshold=1,
#            merge=True,
#        ):
#            img.draw_rectangle(blob.rect())
#            img.draw_cross(blob.cx(), blob.cy())
#        #            print(blob.pixels(),blob.area())
#            lz_flag +=1
#            break

#        if lz_flag == 2:

#            if RED_or_BLUE == 'R':
#                if 'S' == is_Mute:
#                    uart.write("{r}")
#                print("{r}")
#            elif RED_or_BLUE == 'B':
#                if 'S' == is_Mute:
#                    uart.write("{b}")
#                print("{b}")

#        img.draw_rectangle(rect_lz_1)
#        img.draw_rectangle(rect_lz_2)

    elif Task_flag == 4:

        floor = [0,0,0]

        if RED_or_BLUE == 'R' or RED_or_BLUE == 'B':
            for blob in img.find_blobs(
                [thresholds[threshold_index]],
                pixels_threshold=15,
                area_threshold=15,
                merge=True,
            ):
                img.draw_rectangle(blob.rect())
                img.draw_cross(blob.cx(), blob.cy())
                img.draw_string(blob.cx(),blob.cy(), f"({blob.cx()},{blob.cy()})", scale=1)

                for i in range(0,3):
                    for j in range(0,3):
                        if blob.cx() > rect[i][j][0] and blob.cx() < (rect[i][j][0] + rect[i][j][2]) and blob.cy() > rect[i][j][1] and blob.cy() < (rect[i][j][1] + rect[i][j][3]):
                            floor[i] = j+1

#        print("{%d,%d,%d}" % (floor[0],floor[1],floor[2])) #是每层一个！

        if floor[0] > 0 and floor[1] > 0 and floor[2] > 0:
            if 'S' == is_Mute:
                uart.write("{%d,%d,%d}" % (floor[0],floor[1],floor[2]))
            print("{%d,%d,%d}" % (floor[0],floor[1],floor[2]))

        for i in range(0,3):
            for j in range(0,3):
                img.draw_rectangle(rect[i][j])



    #uart.any() ：返回串口缓冲区中的字节数
    for i in range(0,uart.any()):
        try:
            res = uart.read(1).decode('utf-8', 'ignore')
#            print(res)

            if res != '}':
                buf += res
            else :
                buf += res

                if buf == "{B}":
                    RED_or_BLUE = 'B'
                    threshold_index = 2
                elif buf == "{R}":
                    RED_or_BLUE = 'R'
                    threshold_index = 1
                elif buf == "{1}":
                    Task_flag = 1
                elif buf == "{2}":
                    Task_flag = 2
                elif buf == "{3}":
                    Task_flag = 3
                elif buf == "{4}":
                    Task_flag = 4
                elif buf == "{5}":
                    Task_flag = 5
                elif buf == "{M}":
                    is_Mute = 'M'
                elif buf == "{S}":
                    is_Mute = 'S'

                buf = ""
        except Exception as e:
            # 这里处理所有捕获到的异常
            pass
#            print(f"发生异常：{e}")

#    print(clock.fps())
#    print(floor)
#    print(vh)
#    print(vw)
