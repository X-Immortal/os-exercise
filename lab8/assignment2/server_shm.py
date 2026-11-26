# server_shm.py
from multiprocessing import shared_memory
import json
import time

SHM_NAME = "print_task_shm"
BUFFER_SIZE = 1024
STATUS_EMPTY = 0
STATUS_HAS_TASK = 1
STATUS_EXIT = 2
STUDENT_NAME = "谢易轩"
STUDENT_ID = "241250027"


def cleanup_shared_memory():
    try:
        old_shm = shared_memory.SharedMemory(name=SHM_NAME)
    except FileNotFoundError:
        return

    old_shm.close()
    old_shm.unlink()


def set_status(shm, status):
    shm.buf[0] = status


def get_status(shm):
    return shm.buf[0]


def clear_task_area(shm):
    shm.buf[1:] = b"\x00" * (BUFFER_SIZE - 1)


def read_task(shm):
    task_text = bytes(shm.buf[1:]).decode("utf-8").strip("\x00")
    return json.loads(task_text)


def main():
    cleanup_shared_memory()
    shm = shared_memory.SharedMemory(name=SHM_NAME, create=True, size=BUFFER_SIZE)
    task_count = 0

    try:
        print("[server] 学号：{}，姓名：{}".format(STUDENT_ID, STUDENT_NAME))
        print("[server] 已创建共享内存：{}".format(SHM_NAME))
        set_status(shm, STATUS_EMPTY)
        clear_task_area(shm)
        print("[server] 初始状态位 shm.buf[0] = 0，表示共享内存空闲。")
        print("[server] 打印服务已启动，等待 client 写入共享内存...")

        while True:
            status = get_status(shm)
            if status == STATUS_HAS_TASK:
                task_count += 1
                print("\n[server] 检测到状态位 shm.buf[0] = 1，说明有新任务。")
                print("[server] 从共享内存读取第 {} 个打印任务：".format(task_count))
                task = read_task(shm)
                print("学生：{}".format(task["student"]))
                print("文件：{}".format(task["file"]))
                print("页数：{}".format(task["pages"]))
                print("类型：{}".format(task["type"]))
                print("[server] 正在模拟打印...")
                time.sleep(1)
                print("[server] 打印完成。")
                clear_task_area(shm)
                set_status(shm, STATUS_EMPTY)
                print("[server] 读取完成，将状态位改回 shm.buf[0] = 0，通知 client 可以继续写入。")
            elif status == STATUS_EXIT:
                print("\n[server] 检测到状态位 shm.buf[0] = 2，说明任务结束。")
                print("[server] 共处理 {} 个打印任务。".format(task_count))
                print("[server] 打印服务退出。")
                break
            else:
                time.sleep(0.05)
    finally:
        shm.close()
        try:
            shm.unlink()
            print("[server] 已释放共享内存：{}".format(SHM_NAME))
        except FileNotFoundError:
            pass


if __name__ == "__main__":
    main()
