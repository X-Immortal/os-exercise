# receiver.py
import posix_ipc
import mmap

SHM_KEY = "/my_shmem"
SEMAPHORE_SEND_READY = "/sem_send_ready"
SEMAPHORE_RECV_READY = "/sem_recv_ready"
BUFFER_SIZE = 1024


def cleanup_ipc():
    for semaphore_name in (SEMAPHORE_SEND_READY, SEMAPHORE_RECV_READY):
        try:
            posix_ipc.unlink_semaphore(semaphore_name)
        except posix_ipc.ExistentialError:
            pass

    try:
        posix_ipc.unlink_shared_memory(SHM_KEY)
    except posix_ipc.ExistentialError:
        pass

def main():
    # 清理上次异常退出后残留的共享内存和信号量，保证每次启动都是初始状态。
    cleanup_ipc()

    # 创建共享内存，大小为 1024 字节
    shm = posix_ipc.SharedMemory(SHM_KEY, flags=posix_ipc.O_CREAT, size=BUFFER_SIZE)

    # 创建信号量，初始值为 0，表示发送者尚未准备好发送消息
    sem_send_ready = posix_ipc.Semaphore(SEMAPHORE_SEND_READY,
                                         flags=posix_ipc.O_CREAT, initial_value=0)
    # 创建信号量，初始值为 1，表示接收者准备好接收消息
    sem_recv_ready = posix_ipc.Semaphore(SEMAPHORE_RECV_READY,
                                         flags=posix_ipc.O_CREAT, initial_value=1)

    try:
        print("(receiver) Ready to receive message!!")
        # 映射共享内存到内存中
        with mmap.mmap(shm.fd, shm.size, access=mmap.ACCESS_WRITE) as shm_mmap:
            while True:
                # 等待发送者准备好发送消息
                sem_send_ready.acquire()
                # 从共享内存读取消息
                shm_mmap.seek(0)
                message = shm_mmap.read(BUFFER_SIZE).decode('utf-8').strip('\x00')
                print(f"(receiver) received: {message}")
                # 通知发送者可以继续发送消息
                sem_recv_ready.release()
                if message == "bye":
                    break
    finally:
        # 关闭并删除信号量
        cleanup_ipc()
        sem_send_ready.close()
        sem_recv_ready.close()
        # 关闭并删除共享内存
        shm.close_fd()

if __name__ == "__main__":
    main()
