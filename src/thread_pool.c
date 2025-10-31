#include "thread_pool.h"
#include <stdlib.h>
#include <stdio.h>

void initThreadPool(ThreadPool* pool, int thread_num) {
    pool->thread_num = thread_num;
    pool->shutdown = false;
    pool->task_queue_head = NULL;
    pool->task_queue_tail = NULL;
    pool->task_finished_num = 0;
    pool->task_finished_num_target = 0;
    pool->paused = false;


    #ifdef _WIN32
    InitializeCriticalSection(&pool->lock);
    InitializeConditionVariable(&pool->notify);
    InitializeConditionVariable(&pool->task_done);
    pool->threads = (HANDLE*)malloc(sizeof(HANDLE) * thread_num);
    for (int i = 0; i < thread_num; i++) {
        pool->threads[i] = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)workerThread, pool, 0, NULL);
    }
    #else
    pthread_mutex_init(&pool->lock, NULL);
    pthread_cond_init(&pool->notify, NULL);
    pthread_cond_init(&pool->task_done, NULL);
    pool->threads = (pthread_t*)malloc(sizeof(pthread_t) * thread_num);
    for (int i = 0; i < thread_num; i++) {
        pthread_create(&pool->threads[i], NULL, (void* (*)(void*))workerThread, pool);
    }
    #endif
}

void destroyThreadPool(ThreadPool* pool) {
    #ifdef _WIN32
    EnterCriticalSection(&pool->lock);
    pool->shutdown = true;
    WakeAllConditionVariable(&pool->notify);
    LeaveCriticalSection(&pool->lock);
    // printf("Waiting for threads to finish...\n");
    for (int i = 0; i < pool->thread_num; i++) {
        // printf("Joining thread %d...\n", i);
        WaitForSingleObject(pool->threads[i], INFINITE);
        CloseHandle(pool->threads[i]);
    }
    free(pool->threads);
    DeleteCriticalSection(&pool->lock);
    #else
    pthread_mutex_lock(&pool->lock);
    pool->shutdown = true;
    pthread_cond_broadcast(&pool->notify);
    pthread_mutex_unlock(&pool->lock);
    for (int i = 0; i < pool->thread_num; i++) {
        pthread_join(pool->threads[i], NULL);
    }
    free(pool->threads);
    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->notify);
    pthread_cond_destroy(&pool->task_done);
    #endif
}

void workerThread(void* arg) {
    ThreadPool* pool = (ThreadPool*)arg;

    while (1) {
        #ifdef _WIN32
        EnterCriticalSection(&pool->lock);
        #else
        pthread_mutex_lock(&pool->lock);
        #endif

        // Waiting for conditions
        while ((pool->task_queue_head == NULL || pool->paused) && !pool->shutdown) {
            #ifdef _WIN32
            SleepConditionVariableCS(&pool->notify, &pool->lock, INFINITE);
            #else
            pthread_cond_wait(&pool->notify, &pool->lock);
            #endif
        }

        if (pool->shutdown) {
            #ifdef _WIN32
            LeaveCriticalSection(&pool->lock);
            #else
            pthread_mutex_unlock(&pool->lock);
            #endif
            break;
        }

        if (pool->paused) {
            #ifdef _WIN32
            LeaveCriticalSection(&pool->lock);
            #else
            pthread_mutex_unlock(&pool->lock);
            #endif
            continue;
        }
        

        Task* task = pool->task_queue_head;
        if (task != NULL) {
            pool->task_queue_head = task->next;
            if (pool->task_queue_head == NULL) {
                pool->task_queue_tail = NULL;
            }
        }

        #ifdef _WIN32
        LeaveCriticalSection(&pool->lock);
        #else
        pthread_mutex_unlock(&pool->lock);
        #endif

        if (task != NULL) {
            task->function(task->arg);

            #ifdef _WIN32
            EnterCriticalSection(&pool->lock);
            #else
            pthread_mutex_lock(&pool->lock);
            #endif

            pool->task_finished_num++;
            if (pool->task_finished_num == pool->task_finished_num_target) {
                #ifdef _WIN32
                WakeConditionVariable(&pool->task_done);
                #else
                pthread_cond_signal(&pool->task_done);
                #endif
            }

            #ifdef _WIN32
            LeaveCriticalSection(&pool->lock);
            #else
            pthread_mutex_unlock(&pool->lock);
            #endif

            free(task);
            task = NULL;
        }
    }
}

void addTask(ThreadPool* pool, void (*function)(void*), void* arg) {
    if (pool == NULL || function == NULL) {
        return;
    }

    Task* new_task = (Task*)malloc(sizeof(Task));
    if (new_task == NULL) {
        return;
    }

    new_task->function = function;
    new_task->arg = arg;
    new_task->next = NULL;

    #ifdef _WIN32
    EnterCriticalSection(&pool->lock);
    #else
    pthread_mutex_lock(&pool->lock);
    #endif

    if (pool->task_queue_head == NULL) {
        pool->task_queue_head = new_task;
        pool->task_queue_tail = new_task;
    } else {
        pool->task_queue_tail->next = new_task;
        pool->task_queue_tail = new_task;
    }
    pool->task_finished_num_target++;

    #ifdef _WIN32
    WakeConditionVariable(&pool->notify);
    LeaveCriticalSection(&pool->lock);
    #else
    pthread_cond_signal(&pool->notify);
    pthread_mutex_unlock(&pool->lock);
    #endif
}

void addTasknoMutex(ThreadPool* pool, void (*function)(void*), void* arg) {
    if (pool == NULL || function == NULL) {
        return;
    }

    Task* new_task = (Task*)malloc(sizeof(Task));
    if (new_task == NULL) {
        return;
    }

    new_task->function = function;
    new_task->arg = arg;
    new_task->next = NULL;

    if (pool->task_queue_head == NULL) {
        pool->task_queue_head = new_task;
        pool->task_queue_tail = new_task;
    } else {
        pool->task_queue_tail->next = new_task;
        pool->task_queue_tail = new_task;
    }
    pool->task_finished_num_target++;

}

void waitAllTasks(ThreadPool* pool) {
    if (pool == NULL) {
        return;
    }

    #ifdef _WIN32
    EnterCriticalSection(&pool->lock);
    while (pool->task_finished_num < pool->task_finished_num_target) {
        SleepConditionVariableCS(&pool->task_done, &pool->lock, INFINITE);
    }
    LeaveCriticalSection(&pool->lock);
    #else
    pthread_mutex_lock(&pool->lock);
    while (pool->task_finished_num < pool->task_finished_num_target) {
        pthread_cond_wait(&pool->task_done, &pool->lock);
    }
    pthread_mutex_unlock(&pool->lock);
    #endif
}

void suspendThreadPool(ThreadPool* pool) {
    if (pool == NULL) {
        return;
    }

    #ifdef _WIN32
    EnterCriticalSection(&pool->lock);
    pool->paused = true;
    LeaveCriticalSection(&pool->lock);
    #else
    pthread_mutex_lock(&pool->lock);
    pool->paused = true;
    pthread_mutex_unlock(&pool->lock);
    #endif
}

void resumeThreadPool(ThreadPool* pool) {
    if (pool == NULL) {
        return;
    }

    #ifdef _WIN32
    EnterCriticalSection(&pool->lock);
    pool->paused = false;
    WakeAllConditionVariable(&pool->notify);
    LeaveCriticalSection(&pool->lock);
    #else
    pthread_mutex_lock(&pool->lock);
    pool->paused = false;
    pthread_cond_broadcast(&pool->notify);
    pthread_mutex_unlock(&pool->lock);
    #endif
}
