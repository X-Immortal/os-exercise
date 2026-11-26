# sender.py
import sysv_ipc

KEY = 66

def main():
    mq = sysv_ipc.MessageQueue(KEY, flags=sysv_ipc.IPC_CREAT)
    while True:
        # 1. 要求用户输入消息类型（整数值）
        try:
            mtype = int(input("(sender) Please input the message type: "))
        except ValueError:
            print("Invalid input, please input a positive integer.")
            continue
        if mtype <= 0:
            print("Invalid input, please input a positive integer.")
            continue
        # 2. 要求用户输入消息内容
        message = input("(sender) Please input the message content: ")
        # 3. 发送消息
        try:
            mq.send(message, block=False, type=mtype)
        except sysv_ipc.BusyError:
            print("The message can't be sent immediately, perhaps the quene is full, please try again later.")
            continue
        print("(sender) Sent message: {}, type {}".format(message, mtype))
        # 如果消息为 bye ，则退出循环
        if message == "bye":
            break

if __name__ == "__main__":
    main()