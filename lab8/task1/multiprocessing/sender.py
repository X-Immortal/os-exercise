# sender.py
from multiprocessing import resource_tracker, shared_memory
import time

SHM_NAME = "shm"
BUFFER_SIZE = 1024
FLAG_SIZE = 4

def main():
    def set_flag(mflag):
        shm.buf[:FLAG_SIZE] = mflag.to_bytes(FLAG_SIZE, byteorder='big')

    def get_flag():
        return int.from_bytes(shm.buf[:FLAG_SIZE], byteorder='big')

    try:
        # 共享内存
        shm = shared_memory.SharedMemory(name=SHM_NAME)
    except FileNotFoundError:
        print("(sender) shared memory not found, please run receiver.py first")
        return

    # sender 只是连接 receiver 创建的共享内存，不负责 unlink。
    # Python 3.10 的 resource_tracker 会误把独立进程连接的共享内存当成待清理资源。
    resource_tracker.unregister(shm._name, "shared_memory")

    try:
        while True:
            if get_flag() == 0:
                # 输入要发送的消息
                message = input("(sender) input the message to send:\n")
                message_bytes = message.encode().ljust(BUFFER_SIZE - FLAG_SIZE, b'\x00')
                shm.buf[FLAG_SIZE:FLAG_SIZE + len(message_bytes)] = message_bytes
                # 将 flag 设置为 1，并发送消息
                set_flag(1)
                print(f"(sender) sent: {message}")
                if message == "bye":
                    break
            else:
                time.sleep(0.01)
    except KeyboardInterrupt:
        print("\n(sender) interrupted")
    finally:
        # 关闭共享内存
        shm.close()

if __name__ == "__main__":
    main()
