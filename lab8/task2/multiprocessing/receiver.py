# receiver.py
import multiprocessing
from multiprocessing.managers import BaseManager
import queue

class QueueManager(BaseManager):
    pass

def get_queue():
    return q

q = multiprocessing.Queue()

def main():
    QueueManager.register('get_queue', callable=get_queue)
    # 创建管理器
    manager = QueueManager(address=('', 50000), authkey=b'massage_queue')
    manager.start()
    # 创建消息队列
    mq = manager.get_queue()

    while True:
        try:
            timeout = 3
            message = mq.get(timeout=timeout)  # 接收消息
        except queue.Empty:
            print("No message received in {} seconds.".format(timeout))
            continue
        print("(receiver) Received message: {}".format(message))
        # 如果消息为 bye ，则退出循环
        if message == "bye":
            break

    manager.shutdown()

if __name__ == "__main__":
    main()