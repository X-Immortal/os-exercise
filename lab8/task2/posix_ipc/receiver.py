# receiver.py
import posix_ipc

MQ_NAME = "/msg_queue"
CTRL_MQ_NAME = "/msg_control_queue"
TIMEOUT = 3
STUDENT_NAME = "谢易轩"
STUDENT_ID = "241250027"

def main():
    mq = posix_ipc.MessageQueue(name=MQ_NAME, flags=posix_ipc.O_CREAT)
    ctrl_mq = posix_ipc.MessageQueue(name=CTRL_MQ_NAME, flags=posix_ipc.O_CREAT)
    batch_no = 1
    pending_messages = {}
    waiting_batch_no = None
    print("[receiver] 学号：{}，姓名：{}".format(STUDENT_ID, STUDENT_NAME))
    print("[receiver] receiver 一直等待控制消息，不需要主动输入。")
    print("[receiver] 收到 send：从普通队列中按优先级接收本批消息。")
    print("[receiver] 收到 exit：整个通信结束。")
    print("[receiver] 普通消息队列：{}，控制消息队列：{}".format(MQ_NAME, CTRL_MQ_NAME))
    while True:
        # 先从控制队列中接收 send 或 exit 命令
        if waiting_batch_no != batch_no:
            print("\n[receiver] 等待第 {} 批控制消息...".format(batch_no))
            waiting_batch_no = batch_no
        try:
            ctrl_message = ctrl_mq.receive(timeout=TIMEOUT)
        except posix_ipc.BusyError:
            continue

        command = ctrl_message[0].decode()
        if command == "exit":
            print("[receiver] 收到 exit，整个通信结束。")
            break

        if not command.startswith("send:"):
            print("[receiver] 未知控制消息：{}".format(command))
            continue

        current_batch, count = [int(item) for item in command.split(":")[1:]]
        print("[receiver] 收到 send，开始接收第 {} 批消息，共 {} 条。".format(
            current_batch, count))
        print("[receiver] POSIX 消息队列会优先取出优先级更高的消息。")
        received_messages = []
        while len(received_messages) < count:
            if pending_messages.get(current_batch):
                received_messages.append(pending_messages[current_batch].pop(0))
                continue

            # 从普通消息队列中接收消息，POSIX 消息队列会优先返回高优先级消息
            try:
                message, priority = mq.receive(timeout=TIMEOUT)
            except posix_ipc.BusyError:
                print("[receiver] {} 秒内没有收到普通消息，本批接收提前结束。".format(
                    TIMEOUT))
                break

            msg_batch, msg_text = message.decode().split("|", 1)
            msg_batch = int(msg_batch)
            item = (msg_text, priority)
            if msg_batch == current_batch:
                received_messages.append(item)
            else:
                pending_messages.setdefault(msg_batch, []).append(item)
                pending_messages[msg_batch].sort(key=lambda msg: msg[1], reverse=True)

        received_messages.sort(key=lambda msg: msg[1], reverse=True)
        for message, priority in received_messages:
            print("[receiver] Received message: {}, priority: {}".format(
                message, priority))
        print("[receiver] 第 {} 批消息接收结束，通信继续。".format(current_batch))
        batch_no += 1

    # 删除消息队列
    mq.close()
    ctrl_mq.close()
    mq.unlink()
    ctrl_mq.unlink()
    print("[receiver] receiver 程序结束，并删除两个消息队列。")

if __name__ == "__main__":
    main()
