# sender.py
import posix_ipc
import mmap

SHM_KEY = "/my_shmem"
SEMAPHORE_SEND_READY = "/sem_send_ready"
SEMAPHORE_RECV_READY = "/sem_recv_ready"
BUFFER_SIZE = 1024

def main():
    # 打开共享内存
    try:
        shm = posix_ipc.SharedMemory(SHM_KEY)
        # 获取信号量
        sem_send_ready = posix_ipc.Semaphore(SEMAPHORE_SEND_READY)
        sem_recv_ready = posix_ipc.Semaphore(SEMAPHORE_RECV_READY)
    except posix_ipc.ExistentialError:
        print("(sender) shared memory not found, please run receiver.py first")
        return

    print("(sender) waiting for receiver...")
    # 映射共享内存到内存中
    acquired_recv_ready = False
    try:
        with mmap.mmap(shm.fd, shm.size, access=mmap.ACCESS_WRITE) as shm_mmap:
            while True:
                # 等待接收者准备好接收消息
                sem_recv_ready.acquire()
                acquired_recv_ready = True
                # 接收端已准备好接收消息，输入要发送的消息
                message = input("(sender) input the message to send:\n")
                # 写入消息到共享内存
                shm_mmap.seek(0)
                shm_mmap.write(message.encode().ljust(BUFFER_SIZE, b'\x00'))
                print(f"(sender) sent: {message}")
                # 通知接收者可以读取消息
                sem_send_ready.release()
                acquired_recv_ready = False
                if message == "bye":
                    break
    except KeyboardInterrupt:
        print("\n(sender) interrupted")
    finally:
        if acquired_recv_ready:
            sem_recv_ready.release()
        sem_send_ready.close()
        sem_recv_ready.close()
        shm.close_fd()

if __name__ == "__main__":
    main()
