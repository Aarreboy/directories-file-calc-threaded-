/*
 * Systemnära Programmering
 * Summer 24
 * OU3
 *
 * @file             task_queue.h
 * @brief            Declaration and description of functions/structs regarding the 
 *                   task_queue. The task_queue is a queue of task_nodes which can
 *                   keep track of paths and eachother with the purpose of being used in mdu.c
 *                
 *
 * @author           Aaron Myhrberg (ens21amg)
 * @since            2024-08-09
 */

#include <stdio.h>

#define MAX_PATH_LENGTH 4096

typedef struct task_node{
    char *path;
    struct task_node *next;
} task_node ;

typedef struct TaskQueue {
    task_node *front;
    task_node *rear;
} TaskQueue;

/**
 * Creates a task node
 * @param path to store
*/
task_node *create_task_node(char *path);

/**
 * Enqueues the specified node to the queue
 * @param queue
 * @param node
*/
void enqueue(TaskQueue *queue, task_node *node);

/**
 * Dequeues the first node in the queue and returns it.
 * User have to free the node.
 * @param queue
 * @return task_node
*/
task_node *dequeue(TaskQueue *queue);

/**
 * Deallocates the memory for specified node
 * @param node
*/
void free_task_node(task_node *node);

/**
 * Creates an empty TaskQueue.
 * @return TaskQueue
*/
TaskQueue *create_TaskQueue(void);

/**
 * Deallocate the memory of specified queue
 * @param queue
*/
void free_task_queue(TaskQueue *queue);

/**
 * Checks if the queue is empty or not.
 * @return true if empty, false if not.
*/
int isempty(TaskQueue *queue);

/**
 * Gets the path of the first node in the queue.
 * @param queue
 * @return path
*/
const char *getPath(const TaskQueue *queue);

/**
 * Gets the path of a certain node
 * @param node
 * @return path
*/
const char *getPathOfNode(task_node *node);