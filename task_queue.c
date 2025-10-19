/*
 * Systemnära Programmering
 * Summer 24
 * OU3
 *
 * @file             task_queue.c
 * @brief            Defines the functions from task_queue.h. (Implementations for the queue).
 *                
 *
 * @author           Aaron Myhrberg (ens21amg)
 * @since            2024-08-09
 */

#include "task_queue.h"
#include <string.h>
#include <stdlib.h>

#define MAX_PATH_LENGTH 4096


task_node *create_task_node(char *path) {
    task_node *start_node = malloc(sizeof(task_node));
    if (start_node == NULL){
        perror("malloc");
        return NULL;
    }
    
    size_t path_length = strnlen(path, MAX_PATH_LENGTH);
    start_node->path = malloc(path_length + 1);
    if (start_node->path == NULL) {
        free(start_node); 
        perror("malloc");
        return NULL;
    }

    strcpy(start_node->path, path);

    start_node->next = NULL;
    return start_node;
}

TaskQueue *create_TaskQueue(void){
    TaskQueue *queue = malloc(sizeof(TaskQueue));

    queue->front = NULL;
    queue->rear = NULL;
    return queue;
}

void enqueue(TaskQueue *queue, task_node *node){
    if (queue == NULL || node == NULL) {
        return; 
    }

    if(queue->rear == NULL){
        queue->front = node;
        queue->rear = node;
    }
    else{
        queue->rear->next = node;
        queue->rear = node;
    }
}

task_node *dequeue(TaskQueue *queue){
    if(queue == NULL || queue->front == NULL){
        return NULL;
    }
    
    task_node *front_node = queue->front;
    queue->front = queue->front->next;

    if(queue->front == NULL){
        queue->rear = NULL;
    }

    return front_node;
}

void free_task_node(task_node *node){
    free(node->path);
    free(node);
}

void free_task_queue(TaskQueue *queue){
    while(queue->front != NULL){
        task_node *node = dequeue(queue);
        free_task_node(node);
    }

    free(queue);
}

int isempty(TaskQueue *queue){
    if(queue->front == NULL){
        return 1;
    }
    else{
        return 0;
    }
}

const char *getPath(const TaskQueue *queue) {
    if (queue == NULL || queue->front == NULL) {
        return NULL;
    }
    return queue->front->path;
}

const char *getPathOfNode(task_node *node){
    if (node == NULL){
        return NULL;
    }
    return node->path;
}
