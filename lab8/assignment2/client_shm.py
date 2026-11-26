# client_shm.py
from multiprocessing import resource_tracker, shared_memory
import json
import time

SHM_NAME = "print_task_shm"
BUFFER_SIZE = 1024
STATUS_EMPTY = 0
STATUS_HAS_TASK = 1
STATUS_EXIT = 2
STUDENT_NAME = "谢易轩"
STUDENT_ID = "241250027"

PRINT_TASKS = [
    {"student": "张三", "file": "report.pdf", "pages": 10, "type": "普通任务"},
    {"student": "李四", "file": "thesis.docx", "pages": 25, "type": "紧急任务"},
    {"student": "王五", "file": "code.py", "pages": 3, "type": "普通任务"},
]


def set_status(shm, status):
    shm.buf[0] = status


def get_status(shm):
    return shm.buf[0]


def wait_until_empty(shm):
    while get_status(shm) != STATUS_EMPTY:
        print("[client] 当前状态位 shm.buf[0] = {}，说明 server 还没有读取完成，等待...".format(
            get_status(shm)))
        time.sleep(0.5)


def write_task(shm, task):
    task_bytes = json.dumps(task, ensure_ascii=False).encode("utf-8")
    if len(task_bytes) > BUFFER_SIZE - 1:
        raise ValueError("打印任务内容过长，无法写入共享内存。")

    shm.buf[1:] = b"\x00" * (BUFFER_SIZE - 1)
    shm.buf[1:1 + len(task_bytes)] = task_bytes


def main():
    try:
        shm = shared_memory.SharedMemory(name=SHM_NAME)
    except FileNotFoundError:
        print("[client] 未找到共享内存，请先运行 server_shm.py。")
        return

    # client 只连接 server 创建的共享内存，不负责 unlink。
    resource_tracker.unregister(shm._name, "shared_memory")

    try:
        print("[client] 学号：{}，姓名：{}".format(STUDENT_ID, STUDENT_NAME))
        print("[client] 已连接共享内存：{}".format(SHM_NAME))
        print("[client] 说明：client 和 server 共同访问同一块共享内存。")
        print("[client] 状态位约定：0=空闲，1=有任务，2=结束。")

        for index, task in enumerate(PRINT_TASKS, start=1):
            wait_until_empty(shm)
            print("\n[client] 检测状态位 shm.buf[0] = 0，共享内存空闲，可以写入。")
            print("[client] 写入第 {} 个打印任务：{} {} {}页 {}".format(
                index, task["student"], task["file"], task["pages"], task["type"]))
            write_task(shm, task)
            set_status(shm, STATUS_HAS_TASK)
            print("[client] 写入完成，将状态位设置为 shm.buf[0] = 1，通知 server 读取。")

        wait_until_empty(shm)
        set_status(shm, STATUS_EXIT)
        print("\n[client] 所有 3 个任务已写入，将状态位设置为 shm.buf[0] = 2，通知 server 退出。")
    finally:
        shm.close()


if __name__ == "__main__":
    main()
