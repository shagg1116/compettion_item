import os

def simple_rename():
    """简化版重命名函数"""
    folder = "unlimit1"
    prefix = "unlimit"
    
    if not os.path.exists(folder):
        print(f"文件夹 '{folder}' 不存在")
        return
    
    # 获取所有文件并过滤出图片
    files = [f for f in os.listdir(folder) if f.lower().endswith(('.jpg', '.jpeg', '.png', '.bmp'))]
    files.sort()
    j = 328
    for i, filename in enumerate(files, 1):
        old_path = os.path.join(folder, filename)
        ext = os.path.splitext(filename)[1]
        new_name = f"{prefix}_{j}{ext}"
        new_path = os.path.join(folder, new_name)
        j = j + 1
        
        os.rename(old_path, new_path)
        print(f"重命名: {filename} -> {new_name}")
    
    print(f"完成! 共重命名 {len(files)} 个文件")

# 运行简化版
simple_rename()