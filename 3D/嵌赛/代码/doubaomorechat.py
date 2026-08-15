import openai

# 配置豆包API（火山方舟）
openai.api_base = "https://ark.cn-beijing.volces.com/api/v3"
openai.api_key = "49266521-0ac0-4fbb-8866-d9117a11cbe9"

# 初始化对话历史（保存多轮聊天记录，实现连续对话）
conversation_history = []

def chat_with_doubao(user_input, image_url=None):
    """
    与豆包进行对话的核心函数
    :param user_input: 用户的文字提问
    :param image_url: 可选，图片URL（不需要传图时设为None）
    :return: 豆包的回复内容
    """
    # 构造用户消息内容（支持图文/纯文字）
    user_content = []
    # 如果有图片URL，先添加图片信息
    if image_url:
        user_content.append({
            "type": "image_url",
            "image_url": {
                "url": image_url
            }
        })
    # 添加文字内容
    user_content.append({
        "type": "text",
        "text": user_input
    })
    
    # 将用户消息加入对话历史
    conversation_history.append({
        "role": "user",
        "content": user_content if image_url else user_input  # 纯文字时简化格式
    })
    
    try:
        # 调用豆包API
        response = openai.ChatCompletion.create(
            model="doubao-seed-1-8-251228",
            messages=conversation_history,  # 传入完整对话历史实现连续对话
            temperature=0.7
        )
        # 提取豆包的回复
        assistant_reply = response.choices[0].message['content']
        # 将豆包的回复加入对话历史
        conversation_history.append({
            "role": "assistant",
            "content": assistant_reply
        })
        return assistant_reply
    except Exception as e:
        return f"对话失败，错误详情：{str(e)}"

# 主交互逻辑（命令行对话界面）
if __name__ == "__main__":
    print("===== 豆包自由对话助手（支持图文/纯文字，输入 '退出' 结束对话）=====")
    print("提示：如果需要发图片，输入格式为【图片URL|提问内容】，例如：")
    print("https://xxx.com/xxx.png|这张图片里有什么？")
    print("纯文字直接输入即可\n")
    
    while True:
        # 获取用户输入
        user_input = input("你：")
        
        # 退出条件
        if user_input.strip() == "退出":
            print("豆包：再见啦！有问题随时再来找我～")
            break
        
        # 解析是否包含图片URL（分隔符为|）
        image_url = None
        if "|" in user_input:
            parts = user_input.split("|", 1)  # 只分割一次，避免提问里有|
            if parts[0].startswith("http"):  # 判断是否是图片URL
                image_url = parts[0].strip()
                user_input = parts[1].strip()
        
        # 调用对话函数并获取回复
        reply = chat_with_doubao(user_input, image_url)
        print(f"豆包：{reply}\n")