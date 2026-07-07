import cv2
import numpy as np

class HSVThresholdTuner:
    def __init__(self, camera_id=0):
        # HSV 阈值
        self.h_min, self.s_min, self.v_min = 0, 0, 0
        self.h_max, self.s_max, self.v_max = 179, 255, 255

        print(f"正在尝试打开摄像头 {camera_id}...")

        # 关键：使用 CAP_DSHOW 驱动解决 Windows 摄像头卡死问题
        self.cap = cv2.VideoCapture(camera_id, cv2.CAP_DSHOW)

        if not self.cap.isOpened():
            raise Exception(f"错误：无法打开摄像头 {camera_id}")

        # 🔥 不强制设置分辨率！解决 90% 卡死
        width = self.cap.get(cv2.CAP_PROP_FRAME_WIDTH)
        height = self.cap.get(cv2.CAP_PROP_FRAME_HEIGHT)
        print(f"✅ 摄像头已打开，分辨率: {int(width)} × {int(height)}")

        # 创建窗口
        cv2.namedWindow('HSV Threshold Tuner')

        # 滑动条
        cv2.createTrackbar('H Min', 'HSV Threshold Tuner', 0, 179, self.on_trackbar)
        cv2.createTrackbar('H Max', 'HSV Threshold Tuner', 179, 179, self.on_trackbar)
        cv2.createTrackbar('S Min', 'HSV Threshold Tuner', 0, 255, self.on_trackbar)
        cv2.createTrackbar('S Max', 'HSV Threshold Tuner', 255, 255, self.on_trackbar)
        cv2.createTrackbar('V Min', 'HSV Threshold Tuner', 0, 255, self.on_trackbar)
        cv2.createTrackbar('V Max', 'HSV Threshold Tuner', 255, 255, self.on_trackbar)
        cv2.createTrackbar('Open Kernel', 'HSV Threshold Tuner', 0, 10, self.on_trackbar)
        cv2.createTrackbar('Close Kernel', 'HSV Threshold Tuner', 0, 10, self.on_trackbar)

    def on_trackbar(self, val):
        self.h_min = cv2.getTrackbarPos('H Min', 'HSV Threshold Tuner')
        self.h_max = cv2.getTrackbarPos('H Max', 'HSV Threshold Tuner')
        self.s_min = cv2.getTrackbarPos('S Min', 'HSV Threshold Tuner')
        self.s_max = cv2.getTrackbarPos('S Max', 'HSV Threshold Tuner')
        self.v_min = cv2.getTrackbarPos('V Min', 'HSV Threshold Tuner')
        self.v_max = cv2.getTrackbarPos('V Max', 'HSV Threshold Tuner')

        if self.h_min > self.h_max:
            cv2.setTrackbarPos('H Min', 'HSV Threshold Tuner', self.h_max)
        if self.s_min > self.s_max:
            cv2.setTrackbarPos('S Min', 'HSV Threshold Tuner', self.s_max)
        if self.v_min > self.v_max:
            cv2.setTrackbarPos('V Min', 'HSV Threshold Tuner', self.v_max)

    def apply_morphology(self, mask):
        open_kernel = cv2.getTrackbarPos('Open Kernel', 'HSV Threshold Tuner')
        close_kernel = cv2.getTrackbarPos('Close Kernel', 'HSV Threshold Tuner')
        if open_kernel > 0:
            mask = cv2.morphologyEx(mask, cv2.MORPH_OPEN, np.ones((open_kernel, open_kernel), np.uint8))
        if close_kernel > 0:
            mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, np.ones((close_kernel, close_kernel), np.uint8))
        return mask

    def process_frame(self, frame):
        hsv = cv2.cvtColor(frame, cv2.COLOR_BGR2HSV)
        mask = cv2.inRange(hsv, (self.h_min, self.s_min, self.v_min), (self.h_max, self.s_max, self.v_max))
        mask = self.apply_morphology(mask)
        res = cv2.bitwise_and(frame, frame, mask=mask)
        return mask, res

    def update_display(self, frame, mask, res):
        h, w = frame.shape[:2]
        scale = 0.6
        nw, nh = int(w*scale), int(h*scale)
        frame = cv2.resize(frame, (nw, nh))
        mask = cv2.resize(cv2.cvtColor(mask, cv2.COLOR_GRAY2BGR), (nw, nh))
        res = cv2.resize(res, (nw, nh))
        out = np.hstack((frame, mask, res))
        cv2.imshow('HSV Threshold Tuner', out)

    def run(self):
        print("\n==== 操作说明 ====")
        print("按 q 退出 | 按 s 保存 | 按 r 重置")
        while True:
            ret, frame = self.cap.read()
            if not ret:
                print("读取失败")
                break

            mask, res = self.process_frame(frame)
            self.update_display(frame, mask, res)

            # 🔥 防卡死：waitKey 设为 10ms
            k = cv2.waitKey(10) & 0xFF
            if k == ord('q'):
                break
            elif k == ord('s'):
                self.save_thresholds()
            elif k == ord('r'):
                self.reset_thresholds()

        self.cap.release()
        cv2.destroyAllWindows()
        print("✅ 已安全退出")

    def save_thresholds(self):
        with open("hsv_thresholds.txt", "w") as f:
            f.write(f"H_MIN: {self.h_min}\nH_MAX: {self.h_max}\n")
            f.write(f"S_MIN: {self.s_min}\nS_MAX: {self.s_max}\n")
            f.write(f"V_MIN: {self.v_min}\nV_MAX: {self.v_max}\n")
        print("✅ 阈值已保存")

    def reset_thresholds(self):
        cv2.setTrackbarPos('H Min', 'HSV Threshold Tuner', 0)
        cv2.setTrackbarPos('H Max', 'HSV Threshold Tuner', 179)
        cv2.setTrackbarPos('S Min', 'HSV Threshold Tuner', 0)
        cv2.setTrackbarPos('S Max', 'HSV Threshold Tuner', 255)
        cv2.setTrackbarPos('V Min', 'HSV Threshold Tuner', 0)
        cv2.setTrackbarPos('V Max', 'HSV Threshold Tuner', 255)
        print("✅ 已重置")

def main():
    try:
        # 🔥 最重要：如果 0 不行，换成 1
        tuner = HSVThresholdTuner(camera_id=0)
        tuner.run()
    except Exception as e:
        print("错误：", e)

if __name__ == "__main__":
    main()