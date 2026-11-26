# receiver.py
import sysv_ipc
import struct

def main():
    # 定义共享内存的键
    shm_key = 89
    semaphore_send_ready_key = 89
    semaphore_recv_ready_key = 90
    # 创建共享内存，大小为 1024 字节，权限为 0o600
    shm = sysv_ipc.SharedMemory(shm_key, flags=sysv_ipc.IPC_CREAT, size=1024)
    # 创建信号量，初始值为 0，表示发送者尚未准备好发送消息
    semaphore_send_ready = sysv_ipc.Semaphore(semaphore_send_ready_key,
                                              flags=sysv_ipc.IPC_CREAT, initial_value=0)
    # 创建信号量，初始值为 1，表示接收者准备好接收消息
    semaphore_recv_ready = sysv_ipc.Semaphore(semaphore_recv_ready_key,
                                              flags=sysv_ipc.IPC_CREAT, initial_value=1)
    try:
        # 先将消息类型设置为 0，表示准备接收消息
        shm.write(struct.pack('i', 0) + b'\x00' * 1020, offset=0)
        print(f"(receiver) Ready to receive message!!")
        while True:
            # 等待发送者准备好发送消息
            semaphore_send_ready.acquire()
            # 读取消息类型
            mtype_data = shm.read(4, offset=0)
            mtype = struct.unpack('i', mtype_data)[0]
            if mtype != 0:
                # 读取消息内容
                mtext = shm.read(1020, offset=4).decode('utf-8').strip('\x00')
                print(f"(receiver) received: {mtext}")
                # 通知发送者可以继续发送消息
                semaphore_recv_ready.release()
                if mtext == "bye":
                    break
    finally:
        # 分离共享内存
        shm.detach()
        # 移除共享内存
        shm.remove()
        # 移除信号量
        semaphore_send_ready.remove()
        semaphore_recv_ready.remove()

if __name__ == "__main__":
    main()
