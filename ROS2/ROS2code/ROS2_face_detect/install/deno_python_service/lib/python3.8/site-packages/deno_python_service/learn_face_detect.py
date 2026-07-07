import face_recognition
import cv2
from ament_index_python.packages import get_package_share_directory#获取功能包的绝对路径

def main():
    default_image_path = get_package_share_directory('deno_python_service')+'/resource/001.jpg'
    print(f"path:{default_image_path}")
    #使用CV2检测人脸
    image = cv2.imread(default_image_path)
    face_locations = face_recognition.face_locations(image,number_of_times_to_upsample=1,model='hog')
    for top,right,bottom,left in face_locations:
        cv2.rectangle(image,(left,top),(right,bottom),(255,0,0),4)
    cv2.imshow('result',image)
    cv2.waitKey(0)