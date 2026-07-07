import cv2
import numpy as np

class HSVThresholdTuner:
    def __init__(self, image_path=None):
        # 初始化HSV阈值
        self.h_min, self.s_min, self.v_min = 0, 0, 0
        self.h_max, self.s_max, self.v_max = 179, 255, 255
        
        # 创建窗口
        cv2.namedWindow('HSV Threshold Tuner')
        
        # 创建滑动条
        cv2.createTrackbar('H Min', 'HSV Threshold Tuner', 0, 179, self.on_trackbar)
        cv2.createTrackbar('H Max', 'HSV Threshold Tuner', 179, 179, self.on_trackbar)
        cv2.createTrackbar('S Min', 'HSV Threshold Tuner', 0, 255, self.on_trackbar)
        cv2.createTrackbar('S Max', 'HSV Threshold Tuner', 255, 255, self.on_trackbar)
        cv2.createTrackbar('V Min', 'HSV Threshold Tuner', 0, 255, self.on_trackbar)
        cv2.createTrackbar('V Max', 'HSV Threshold Tuner', 255, 255, self.on_trackbar)
        
        # 加载图像
        if image_path:
            self.image = cv2.imread(image_path)
            if self.image is None:
                print(f"无法加载图像: {image_path}")
                self.image = self.create_sample_image()
        else:
            self.image = self.create_sample_image()
            
        # 更新显示
        self.update_display()
        
    def create_sample_image(self):
        """创建一个示例图像，包含不同颜色的区域"""
        height, width = 300, 400
        image = np.zeros((height, width, 3), dtype=np.uint8)
        
        # 添加不同颜色的矩形
        colors = [
            (0, 0, 255),    # 红色
            (0, 255, 0),    # 绿色
            (255, 0, 0),    # 蓝色
            (0, 255, 255),  # 黄色
            (255, 0, 255),  # 紫色
            (255, 255, 0),  # 青色
        ]
        
        rect_width = width // 3
        rect_height = height // 2
        
        for i, color in enumerate(colors):
            x = (i % 3) * rect_width
            y = (i // 3) * rect_height
            cv2.rectangle(image, (x, y), (x + rect_width, y + rect_height), color, -1)
            
        return image
    
    def on_trackbar(self, val):
        """滑动条回调函数"""
        self.h_min = cv2.getTrackbarPos('H Min', 'HSV Threshold Tuner')
        self.h_max = cv2.getTrackbarPos('H Max', 'HSV Threshold Tuner')
        self.s_min = cv2.getTrackbarPos('S Min', 'HSV Threshold Tuner')
        self.s_max = cv2.getTrackbarPos('S Max', 'HSV Threshold Tuner')
        self.v_min = cv2.getTrackbarPos('V Min', 'HSV Threshold Tuner')
        self.v_max = cv2.getTrackbarPos('V Max', 'HSV Threshold Tuner')
        
        # 确保最小值不超过最大值
        if self.h_min > self.h_max:
            cv2.setTrackbarPos('H Min', 'HSV Threshold Tuner', self.h_max)
            self.h_min = self.h_max
        if self.s_min > self.s_max:
            cv2.setTrackbarPos('S Min', 'HSV Threshold Tuner', self.s_max)
            self.s_min = self.s_max
        if self.v_min > self.v_max:
            cv2.setTrackbarPos('V Min', 'HSV Threshold Tuner', self.v_max)
            self.v_min = self.v_max
            
        self.update_display()
    
    def update_display(self):
        """更新显示图像和阈值结果"""
        # 转换为HSV颜色空间
        hsv = cv2.cvtColor(self.image, cv2.COLOR_BGR2HSV)
        
        # 应用阈值
        lower_bound = np.array([self.h_min, self.s_min, self.v_min])
        upper_bound = np.array([self.h_max, self.s_max, self.v_max])
        mask = cv2.inRange(hsv, lower_bound, upper_bound)
        result = cv2.bitwise_and(self.image, self.image, mask=mask)
        
        # 显示原始图像、掩码和结果
        display = np.hstack([self.image, cv2.cvtColor(mask, cv2.COLOR_GRAY2BGR), result])
        
        # 添加标签
        font = cv2.FONT_HERSHEY_SIMPLEX
        cv2.putText(display, 'Original', (10, 30), font, 1, (255, 255, 255), 2)
        cv2.putText(display, 'Mask', (self.image.shape[1] + 10, 30), font, 1, (255, 255, 255), 2)
        cv2.putText(display, 'Result', (2*self.image.shape[1] + 10, 30), font, 1, (255, 255, 255), 2)
        
        # 显示当前阈值
        threshold_text = f'H: [{self.h_min}, {self.h_max}]  S: [{self.s_min}, {self.s_max}]  V: [{self.v_min}, {self.v_max}]'
        cv2.putText(display, threshold_text, (10, display.shape[0] - 10), font, 0.5, (255, 255, 255), 1)
        
        cv2.imshow('HSV Threshold Tuner', display)
    
    def run(self):
        """运行调试工具"""
        print("使用滑动条调整HSV阈值")
        print("按 's' 键保存当前阈值")
        print("按 'r' 键重置阈值")
        print("按 'q' 或 ESC 键退出")
        
        while True:
            key = cv2.waitKey(1) & 0xFF
            if key == ord('q') or key == 27:  # 'q' 或 ESC
                break
            elif key == ord('s'):  # 保存阈值
                self.save_thresholds()
            elif key == ord('r'):  # 重置阈值
                self.reset_thresholds()
    
    def save_thresholds(self):
        """保存当前阈值到文件"""
        thresholds = {
            'H_MIN': self.h_min,
            'H_MAX': self.h_max,
            'S_MIN': self.s_min,
            'S_MAX': self.s_max,
            'V_MIN': self.v_min,
            'V_MAX': self.v_max
        }
        
        with open('hsv_thresholds.txt', 'w') as f:
            for key, value in thresholds.items():
                f.write(f"{key}: {value}\n")
        
        print("阈值已保存到 hsv_thresholds.txt")
    
    def reset_thresholds(self):
        """重置阈值为默认值"""
        cv2.setTrackbarPos('H Min', 'HSV Threshold Tuner', 0)
        cv2.setTrackbarPos('H Max', 'HSV Threshold Tuner', 179)
        cv2.setTrackbarPos('S Min', 'HSV Threshold Tuner', 0)
        cv2.setTrackbarPos('S Max', 'HSV Threshold Tuner', 255)
        cv2.setTrackbarPos('V Min', 'HSV Threshold Tuner', 0)
        cv2.setTrackbarPos('V Max', 'HSV Threshold Tuner', 255)
        
        self.h_min, self.s_min, self.v_min = 0, 0, 0
        self.h_max, self.s_max, self.v_max = 179, 255, 255
        
        self.update_display()
        print("阈值已重置")

def main():
    # 使用方法1: 使用示例图像
    # tuner = HSVThresholdTuner()
    
    # 使用方法2: 使用自己的图像
    tuner = HSVThresholdTuner('person_215.jpg')  # 替换为你的图像路径
    
    tuner.run()
    cv2.destroyAllWindows()

if __name__ == "__main__":
    main()