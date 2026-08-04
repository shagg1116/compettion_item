import sensor
import time
from pyb import UART, Pin, Timer


sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)
sensor.set_windowing([62,20,168,220])
sensor.skip_frames(time=2000)
#sensor.set_vflip(True)
#sensor.set_hmirror(True)
sensor.set_auto_gain(False)  # must be turned off for color tracking
sensor.set_auto_whitebal(False)  # must be turned off for color tracking
clock = time.clock()

uart_arm = UART(1, 230400, timeout_char=5)
uart = UART(3, 230400, timeout_char=1)
arm_buf = ""
buf = ""

tim = Timer(4, freq=100)  # Frequency in Hz
ch3 = tim.channel(3, Timer.PWM, pin=Pin("P9"), pulse_width_percent=100)

threshold_index = 3  # 1 for red, 2 for blue

thresholds = [
    (43, 43, -19, -19, -19, -19),   # null
    (5, 100, 32, 127, -18, 76),     # red
    (10, 100, -44, 16, -128, -20),  # blue
    (0, 100, -128, -17, -45, 31),   # green
    (65, 100, -128, 127, -128, 127) # white
]


RED_or_BLUE = 'R'


vh = 220
vw = 165

rect_green = (int(vw*0.78),int(vh*0.10),int(vw*0.12),int(vh*0.08))
rect_ball = (int(vw*0.68),int(vh*0.02),int(vw*0.34),int(vh*0.24))
#rect_color = (0,int(vh*0.35),int(vw*0.95),int(vh*0.65))    #识别到坑里面的了
rect_color = (int(vw*0.03),int(vh*0.55),int(vw*0.95),int(vh*0.45))

ball = '0'
color = '0'


while True:
    clock.tick()
    img = sensor.snapshot()

    ch3.pulse_width_percent(0)
    ball = '0'
    color = '0'

    blobs = img.find_blobs(
                            [thresholds[3]],
                            roi = rect_green,
                            pixels_threshold=20,
                            area_threshold=20,
                            merge=True,
                        )


    if len(blobs) > 0:
        for blob in blobs:
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())
            img.draw_string(blob.cx(),blob.cy(), "G", scale=1)
#            print("no ball")

    elif len(blobs) == 0:
        for blob in img.find_blobs(
            [thresholds[1]],#red
            roi = rect_ball,
            pixels_threshold=1,
            area_threshold=1,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())
            img.draw_string(blob.cx(),blob.cy(), "R", scale=1)
            ball = 'r'

        for blob in img.find_blobs(
            [thresholds[2]],
            roi = rect_ball,
            pixels_threshold=1,
            area_threshold=1,
            merge=True,
        ):
            img.draw_rectangle(blob.rect())
            img.draw_cross(blob.cx(), blob.cy())
            img.draw_string(blob.cx(),blob.cy(), "B", scale=1)
            ball = 'b'

        if ball == '0':
            for blob in img.find_blobs(
                [thresholds[4]],
                roi = rect_ball,
                pixels_threshold=1,
                area_threshold=1,
                merge=True,
            ):
                img.draw_rectangle(blob.rect())
                img.draw_cross(blob.cx(), blob.cy())
                img.draw_string(blob.cx(),blob.cy(), "W", scale=1)
                ball = 'w'

    for blob in img.find_blobs(
        [thresholds[1]],
        roi = rect_color,
        pixels_threshold=20,
        area_threshold=20,
        merge=True,
    ):
        img.draw_rectangle(blob.rect())
        img.draw_cross(blob.cx(), blob.cy())
        img.draw_string(blob.cx(),blob.cy(), "R", scale=1)
        color = 'r'

    for blob in img.find_blobs(
        [thresholds[2]],
        roi = rect_color,
        pixels_threshold=20,
        area_threshold=20,
        merge=True,
    ):
        img.draw_rectangle(blob.rect())
        img.draw_cross(blob.cx(), blob.cy())
        img.draw_string(blob.cx(),blob.cy(), "B", scale=1)
        color = 'b'


    uart.write("[%c,%c]" % (ball,color))
    print("[%c,%c]" % (ball,color))


    img.draw_rectangle(rect_green)
    img.draw_rectangle(rect_ball)
    img.draw_rectangle(rect_color)


    for i in range(0,uart_arm.any()):
        try:
            res = uart_arm.read(1).decode('utf-8', 'ignore')
#            print(res)
            if res != '}':
                arm_buf += res
            else :
                arm_buf += res
                uart.write(arm_buf)

                arm_buf = ""
        except Exception as e:
            # 这里处理所有捕获到的异常
            pass
#            print(f"arm_err：{e}")


    for i in range(0,uart.any()):
        try:
            res = uart.read(1).decode('utf-8', 'ignore')
            print(res)
            if res != '}':
                buf += res
            else :
                buf += res
                uart_arm.write(buf)

                buf = ""
        except Exception as e:
            # 这里处理所有捕获到的异常
            pass
#            print(f"发生异常：{e}")

#    print(int(clock.fps()))
#    print(type(int(clock.fps())))

#    uart.write("{%d}" % (int(clock.fps())))

