# sender.py
import multiprocessing
from multiprocessing.managers import BaseManager

class QueueManager(BaseManager):
    pass

def main():
    QueueManager.register('get_queue')
    manager = QueueManager(address=('', 50000), authkey=b'massage_queue')
    try:
        manager.connect()
    except ConnectionRefusedError:
        print("Connection refused. Is the server running?")
        return

    # 消息队列
    mq = manager.get_queue()
    while True:
        # 获取用户输入的消息
        message = input("Enter a message: ")
        try:
            mq.put(message, timeout=3)
        except multiprocessing.TimeoutError:
            print("(sender) Timeout")
            break
        print("(sender) Sent message: ", message)

        if message == "bye":
            break

if __name__ == "__main__":
    main()