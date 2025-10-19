/*
 * Systemnära Programmering
 * Summer 24
 * OU3
 *
 * @file             mdu.h
 * @brief            Declaration and descriptions of functions and structs
 *                   used in mdu.c.
 *
 * @author           Aaron Myhrberg (ens21amg)
 * @since            2024-08-09
 */

#ifndef MDU_H
#define MDU_H

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pthread.h>
#include <semaphore.h>
#include <getopt.h>
#include <linux/limits.h>
#include "task_queue.h"

#define MAX_PATH 4096

typedef struct ThreadArgs {
    off_t size;
    TaskQueue *queue;
    int exitcode;
    pthread_mutex_t *mutex;
    pthread_cond_t *condition;
    int current_threads;

} ThreadArgs;

/**
 * The function calculates the size of tasks in the
 * Taskqueue. The tasks is directories.
 * @param queue A TaskQueue to store tasks
 * @param thread_counter the number of threads to use.
 * @return the totalt size calculated from the task/directory
*/
off_t calc_total_size_threaded(int thread_counter, ThreadArgs *arguments);

/**
 * The function checks if there are currently any working threads.
 * @return returns 1 if true an no threads are working. Else 0.
*/
int no_threads_working(ThreadArgs *arguments);

/**
 * The function checks if a path is a directory
 * @param path
 * @return true if it is a directory else false.
*/
int isDir(const char *path);

/**
 * Calculates the size of a file
 * @param file_path
 * @return the size of the file in blocks of 512. 
*/
off_t calculate_file_size(const char *file_path);

/**
 * Function orchestrates the multithreaded processing of tasks from a shared queue, 
 * ensuring synchronization and coordination among threads.
 * @param args. An ThreadArgs struct that holds the totalt size and queue.
*/
void *process_task_queue(void *args);

/**
 * The function is responsible for adding the new calculated sizes
 * to be stored in args. 
 * @param path. Path to file/dir
 * @param task.
 * @param args. An ThreadArgs struct that holds the totalt size and queue.
*/
void process_directory(const char *path, task_node *task, void *args);

/**
 * The version to calculate the totalt size without threads. A recursive
 * function
 * @param dir_path.
 * @return size of file/directory.
*/
off_t calculate_directory_size(const char *dir_path, int *exit_code);

/**
 * Creates the ThreadArgs struct containing shared data and mutexes.
 * Also enqueues a tasknode to the queue containing the path.
 * @param path.
 * @return ThreadArgs
*/
ThreadArgs *create_thread_args(char *path);

/**
 * Frees the memory of a ThreadArgs struct
 * @param args
 * @return void
*/
void free_thread_args(ThreadArgs *args);

/**
 * Increment the number of working threads in our ThreadArgs
 * @param args
 * @return void
*/
void add_working_thread(ThreadArgs *args);

/**
 * Decrement the number of working threads in our ThreadArgs by
 * firstly locking mutex and then unlocking when done.
 * @param args
 * @return void
*/
void remove_working_thread(ThreadArgs *args);

/**
 * Checks if our queue is empty but first locking our mutex.
 * @param queue
 * @param args
 * @return 1/true or 0/false
*/
int safe_isempty(TaskQueue *queue, ThreadArgs *args);



#endif // MDU_H
