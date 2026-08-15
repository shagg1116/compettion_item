# doubao_api.py
import openai
import sys
import json

# 配置豆包API（火山方舟）
openai.api_base = "https://ark.cn-beijing.volces.com/api/v3"
openai.api_key = "49266521-0ac0-4fbb-8866-d9117a11cbe9"

# 初始化对话历史（全局变量，保持会话）
conversation_history = []

def chat_with_doubao(user_input, image_url=None):
    """
    与豆包进行对话的核心函数
    :param user_input: 用户的文字提问
    :param image_url: 可选，图片URL
    :return: 豆包的回复内容（字符串）
    """
    # 构造用户消息内容
    user_content = []
    if image_url:
        user_content.append({
            "type": "image_url",
            "image_url": {"url": image_url}
        })
    user_content.append({"type": "text", "text": user_input})
    
    # 添加到对话历史
    conversation_history.append({
        "role": "user",
        "content": user_content if image_url else user_input
    })
    
    try:
        # 调用API
        response = openai.ChatCompletion.create(
            model="doubao-seed-1-8-251228",
            messages=conversation_history,
            temperature=0.7
        )
        assistant_reply = response.choices[0].message['content']
        conversation_history.append({
            "role": "assistant",
            "content": assistant_reply
        })
        return assistant_reply
    except Exception as e:
        return f"对话失败：{str(e)}"

# 供C++调用的入口（接收命令行参数）
if __name__ == "__main__":
    # 参数格式：python doubao_api.py "用户提问" ["图片URL"]
    if len(sys.argv) < 2:
        print(json.dumps({"status": "error", "msg": "缺少提问参数"}))
        sys.exit(1)
    
    user_input = sys.argv[1]
    image_url = sys.argv[2] if len(sys.argv) >= 3 else None
    
    # 调用核心函数
    reply = chat_with_doubao(user_input, image_url)
    # 用JSON输出结果（方便C++解析）
    print(json.dumps({"status": "success", "reply": reply}))
    sys.exit(0)