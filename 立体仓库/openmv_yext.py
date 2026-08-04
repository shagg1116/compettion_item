# LCD显示例程 - 带标志位 + LCD关闭时输出PWM驱动舵机到90°(中间)
import sensor
import display
from pyb import UART
from pyb import Timer, Pin

# ===================== 开关标志位 =====================
USE_LCD = False  # True=启用LCD, False=禁用LCD+舵机PWM输出
# ======================================================

# 初始化串口
uart = UART(3, 9600)
uart.init(9600, bits=8, parity=None, stop=1)

# ===================== 舵机PWM初始化（B15+TIM8适配版） =====================
# 舵机标准配置：50Hz周期 = 20ms
# 引脚：B15 对应 Timer 8 Channel 2N（OpenMV H7 Plus 可用，无占用）
servo_tim = Timer(4, freq=50)
# TIM8_CH2N 对应 B15 引脚
servo = servo_tim.channel(2, Timer.PWM, pin=Pin("P8"))
# 角度对应：0°=500us, 90°=1500us, 180°=2500us
SERVO_MID = 2500  # 90° 中间位置
# ======================================================

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QQVGA2)

# 只有开启LCD时才初始化屏幕
lcd = None
if USE_LCD:
    lcd = display.SPIDisplay()

# 初始关闭舵机PWM，避免开机乱动
servo.pulse_width(0)

while True:
    img = sensor.snapshot()

    if USE_LCD:
        # 开启LCD：显示图像，关闭舵机PWM
        lcd.write(img)
        servo.pulse_width(0)
    else:
        # 关闭LCD：舵机转到90°中间，串口发送0
        servo.pulse_width(SERVO_MID)
        uart.write("0")
