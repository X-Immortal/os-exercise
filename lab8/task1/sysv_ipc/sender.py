# sender.py
import sysv_ipc

def main():
    # 共享内存的键，与接收方一致
    shm_key = 89
    # 信号量的键，要与接收方一致
    semaphore_send_ready_key = 89
    semaphore_recv_ready_key = 90
    # 打开共享内存
    try:
        shm = sysv_ipc.SharedMemory(shm_key, size=1024)
    except sysv_ipc.ExistentialError:
        print(f"(sender) shared memory not found, please run receiver.py first")
        return
    # 获取信号量
    semaphore_send_ready = sysv_ipc.Semaphore(semaphore_send_ready_key)
    semaphore_recv_ready = sysv_ipc.Semaphore(semaphore_recv_ready_key)
    try:
        print(f"(sender) waiting for receiver...")
        while True:
            # 等待接收方的信号量，阻塞在此处，直到接收方释放信号量
            semaphore_recv_ready.acquire()
            # 接收端已准备好接收消息，输入要发送的消息
            message = input("(sender) input the message to send:\n")
            # 将消息类型设置为 1，并发送消息
            shm.write((1).to_bytes(4, byteorder='big') +
                      message.encode().ljust(1020, b'\x00'), offset=0)
            print(f"(sender) sent: {message}")
            # 释放信号量，通知接收方可以读取消息
            semaphore_send_ready.release()
            if message == "bye":
                break
    finally:
        # 分离共享内存
        shm.detach()

if __name__ == "__main__":
    main()