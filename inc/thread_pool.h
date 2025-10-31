#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct Task{
    void (*function)(void*);
    void* arg;
    struct Task* next;
}Task;

typedef struct ThreadPool{
    #ifdef _WIN32
    HANDLE* threads;
    CRITICAL_SECTION lock;
    CONDITION_VARIABLE notify;
    CONDITION_VARIABLE task_done;
    #else
    pthread_t* threads;
    pthread_mutex_t lock;
    pthread_cond_t notify;
    pthread_cond_t task_done;
    #endif
    Task* task_queue_head;
    Task* task_queue_tail;
    size_t task_finished_num;
    size_t task_finished_num_target;
    int thread_num;
    bool shutdown;
    bool paused;
}ThreadPool;

void initThreadPool(ThreadPool* pool, int thread_num);
void destroyThreadPool(ThreadPool* pool);
void workerThread(void* arg);
void addTask(ThreadPool* pool, void (*function)(void*), void* arg);
void waitAllTasks(ThreadPool* pool);
void suspendThreadPool(ThreadPool* pool);
void resumeThreadPool(ThreadPool* pool);
void addTasknoMutex(ThreadPool* pool, void (*function)(void*), void* arg);

#endif