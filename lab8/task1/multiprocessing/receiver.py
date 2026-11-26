# receiver.py
from multiprocessing import shared_memory
import time

SHM_NAME = "shm"
BUFFER_SIZE = 1024
FLAG_SIZE = 4


def cleanup_shared_memory():
    try:
        old_shm = shared_memory.SharedMemory(name=SHM_NAME)
    except FileNotFoundError:
        return

    old_shm.close()
    old_shm.unlink()

def main():
    def set_flag(mflag):
        shm.buf[:4] = mflag.to_bytes(4, byteorder='big')

    def get_flag():
        return int.from_bytes(shm.buf[:FLAG_SIZE], byteorder='big')

    cleanup_shared_memory()

    # 创建共享内存，使用字节数组存储数据
    shm = shared_memory.SharedMemory(name=SHM_NAME, create=True, size=BUFFER_SIZE)

    try:
        # 先将 flag 设置为 0，表示准备接收消息。
        # flag 起到信号量的作用，当 flag 不为 0 时，表示有消息到来。
        set_flag(0)
        while True:
            # 读取消息类型
            flag = get_flag()
            if flag != 0:
                # 读取消息内容
                mtext = bytearray(shm.buf[FLAG_SIZE:]).decode('utf-8').strip('\x00')
                print(f"(receiver) received: {mtext}")
                # 重置 flag 为 0
                set_flag(0)
                if mtext == "bye":
                    break
            else:
                time.sleep(0.01)
    except KeyboardInterrupt:
        print("\n(receiver) interrupted")
    finally:
        # 关闭共享内存
        shm.close()
        # 释放共享内存
        try:
            shm.unlink()
        except FileNotFoundError:
            pass

if __name__ == "__main__":
    main()
