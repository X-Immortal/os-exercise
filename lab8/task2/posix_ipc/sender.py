# sender.py
import posix_ipc

MQ_NAME = "/msg_queue"
CTRL_MQ_NAME = "/msg_control_queue"
TIMEOUT = 3
STUDENT_NAME = "谢易轩"
STUDENT_ID = "241250027"

def main():
    mq = posix_ipc.MessageQueue(name=MQ_NAME, flags=posix_ipc.O_CREAT)
    ctrl_mq = posix_ipc.MessageQueue(name=CTRL_MQ_NAME, flags=posix_ipc.O_CREAT)
    messages = []
    batch_no = 1
    print("[sender] 学号：{}，姓名：{}".format(STUDENT_ID, STUDENT_NAME))
    print("[sender] 普通消息不会立即发送，会先暂存在本进程中。")
    print("[sender] 输入 send：一次性发送当前暂存的所有消息。")
    print("[sender] 输入 exit：通知 receiver 退出，并结束 sender 程序。")
    print("[sender] 普通消息队列：{}，控制消息队列：{}".format(MQ_NAME, CTRL_MQ_NAME))
    while True:
        # 从键盘输入消息
        message = input("\n[sender] 请输入消息内容(send/exit)：")
        if message == "send":
            if len(messages) == 0:
                print("[sender] 当前没有暂存消息，本次 send 不发送任何内容。")
                continue

            print("[sender] 收到 send，开始发送第 {} 批消息，共 {} 条。".format(
                batch_no, len(messages)))
            try:
                for msg, priority in messages:
                    mq.send("{}|{}".format(batch_no, msg),
                            timeout=TIMEOUT, priority=priority)
                    print("[sender] 已发送到普通队列：{}, priority: {}".format(
                        msg, priority))
                ctrl_mq.send("send:{}:{}".format(batch_no, len(messages)),
                             timeout=TIMEOUT)
            except posix_ipc.BusyError:
                print("Message queue is full. Try again later.")
                continue
            print("[sender] 已向控制队列发送 send，通知 receiver 接收第 {} 批消息。".format(
                batch_no))
            messages.clear()
            batch_no += 1
            continue

        if message == "exit":
            if len(messages) != 0:
                print("[sender] 还有 {} 条消息未 send，这些暂存消息不会再发送。".format(
                    len(messages)))
            print("[sender] 收到 exit，向控制队列发送退出通知。")
            ctrl_mq.send("exit", timeout=TIMEOUT)
            break

        # 输入消息优先级
        try:
            priority = int(input("[sender] 请输入该消息优先级(数字越大优先级越高)："))
        except ValueError:
            print("[sender] 优先级输入无效，使用默认优先级 0。")
            priority = 0

        # 普通消息先暂存，输入 send 后再统一发送
        messages.append((message, priority))
        print("[sender] 已暂存第 {} 批第 {} 条消息：{}, priority: {}".format(
            batch_no, len(messages), message, priority))

    mq.close()
    ctrl_mq.close()
    print("[sender] sender 程序结束。")

if __name__ == "__main__":
    main()
