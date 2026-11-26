# receiver.py
import sysv_ipc

KEY = 66

def main():
    mq = sysv_ipc.MessageQueue(KEY, flags=sysv_ipc.IPC_CREAT)
    while True:
        # 要求用户输入希望接收的消息类型（整数值）
        # 如果用户输入的值为 0 ，则表示接收队列中的第一个消息，无论类型
        try:
            mtype = int(input("(receiver) Please input the message type: "))
        except ValueError:
            print("Invalid input, please input a positive integer.")
            continue
        # 从消息队列中接收消息
        try:
            message, _ = mq.receive(block=False, type=mtype)
        except sysv_ipc.BusyError:
            if mtype == 0:
                print("No message in the queue now.")
            else:
                print("No message of type {} in the queue now.".format(mtype))
            continue

        print("(receiver) Received message: {}".format(message))
        # 如果消息为 bye ，则退出循环
        if message == "bye":
            break

    # 删除消息队列
    mq.remove()

if __name__ == "__main__":
    main()