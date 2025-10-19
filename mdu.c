/*
 * Systemnära Programmering
 * Summer 24
 * OU1
 *
 * @file             mdu.c
 * @brief            A program that calculates the size of specified directories/files.
 *                   How to use : 
 *                   mdu -j {number of threads} {file} [files ...]
 *                   
 *                   The result gives the same output as :
 *                   du -s -l -B512 {file} [files ...]     
 * 
 * @author           Aaron Myhrberg (ens21amg)
 * @since            2024-08-09
 */
#include "mdu.h"

int main(int argc, char *argv[])
{       
    int thread_counter = 0;
    int opt;
    char *endptr;
    int exit_code = 0;

    while ((opt = getopt(argc, argv, "j:")) != -1)
    {
        switch (opt)
        {
        case 'j':
            endptr = NULL;
            thread_counter = strtol(optarg, &endptr, 10);

            if (*endptr != '\0' && *endptr != '\n')
            {
                fprintf(stderr, "Invalid integer argument: %s\n", optarg);
                exit_code = 1;
                exit(EXIT_FAILURE);
            }
            break;

        case '?':
            fprintf(stderr, "Usage :  mdu -j {number of threads} {file} [files ...] \n");
            exit_code = 1;
            exit(EXIT_FAILURE);
        }
    }

    char *path;
    if (argc > optind)
    {
        for (int i = optind; i < argc; i++)
        {
            path = argv[i];
            struct stat path_stat;

            //checking if the first path is working.
            if (lstat(path, &path_stat) == -1){
                perror("lstat failed");
                continue; 
            }

            off_t size;
            if (thread_counter > 0)
            {
                ThreadArgs *threadArgs = create_thread_args(path);
                if(threadArgs == NULL){
                    fprintf(stderr,"Creating threadArgs failed\n");
                }
                
                char *path_copy = strdup(threadArgs->queue->front->path);
                if(path_copy == NULL){
                    fprintf(stderr,"Memory allocation for strdup has failed\n");
                }

                size = calc_total_size_threaded(thread_counter, threadArgs);

                printf("%ld\t%s\n", size, path_copy);
                free(path_copy);
                exit_code = threadArgs->exitcode;
                free_thread_args(threadArgs);
            }
            else
            {
                struct stat path_stat;

                if (lstat(path, &path_stat) == -1)
                {
                    perror("lstat failed\n");
                    exit_code = 1;
                    exit(EXIT_FAILURE);
                }

                if (S_ISREG(path_stat.st_mode))
                {
                    if(access(path, R_OK) != 0){
                        exit_code = 1;
                        perror("access");
                    }
                    size = calculate_file_size(path);
                }
                else if (S_ISDIR(path_stat.st_mode))
                {
                    size = calculate_directory_size(path, &exit_code);
                }
                printf("%ld\t%s\n", size, path);
            }
        }
    }

    return exit_code;
}

off_t calc_total_size_threaded(int thread_counter, ThreadArgs *args)
{
    const char *path = getPath(args->queue);
    if (!isDir(path))
    {
        return calculate_file_size(path);
    }

    pthread_t th[thread_counter];

    struct stat file_stat;
    if (lstat(args->queue->front->path, &file_stat) == -1)
    {
        perror("lstat");
        args->exitcode = 1;
        exit(EXIT_FAILURE);
    }

    args->size = file_stat.st_blocks;
    pthread_mutex_lock(args->mutex);
    for (int i = 0; i < thread_counter; i++)
    {
        if (pthread_create(&th[i], NULL, process_task_queue, args) != 0)
        {
            perror("Failed to create thread");
            args->exitcode = 1;
            exit(EXIT_FAILURE);
        }
    }
    pthread_mutex_unlock(args->mutex);

    for (int i = 0; i < thread_counter; i++)
    {
        if (pthread_join(th[i], NULL) != 0)
        {
            printf("Waiting for thread");
            args->exitcode = 1;
            perror("Failed to join thread");
        }
    }
    return args->size;
}

void *process_task_queue(void *args)
{   
    ThreadArgs *arguments = (ThreadArgs *)args;
    TaskQueue *queue = arguments->queue;

    while (1)
    {   
        //safe_isempty only locks mutex, does not unlock.
        while (safe_isempty(queue, args)) 
        {
            if (no_threads_working(arguments))
            {
                pthread_cond_broadcast(arguments->condition);
                pthread_mutex_unlock(arguments->mutex);
               
                return NULL;
            }
            else
            {
                pthread_cond_wait(arguments->condition, arguments->mutex);
                pthread_mutex_unlock(arguments->mutex);
            }
        }

        task_node *task = dequeue(queue);
        add_working_thread(args);
        const char *path = getPathOfNode(task);
        pthread_mutex_unlock(arguments->mutex);

        process_directory(path, task, args);
    }

    return NULL;
}

void process_directory(const char *path, task_node *task, void *args)
{
    ThreadArgs *arguments = (ThreadArgs *)args;
    TaskQueue *queue = arguments->queue;
    if (path != NULL)
    {
        if(access(path, R_OK) == 0)
        {
            DIR *directory = opendir(path);
            if (directory == NULL)
            {
                pthread_mutex_lock(arguments->mutex);
                arguments->exitcode = 1;
                pthread_mutex_unlock(arguments->mutex);
                perror("opening dir failed");
                return;
            }

            struct dirent *dir_read;
            char currentpath[MAX_PATH];

            while ((dir_read = readdir(directory)) != NULL)
            {
                if (strcmp(dir_read->d_name, ".") == 0 || strcmp(dir_read->d_name, "..") == 0)
                {
                    continue;
                }
                snprintf(currentpath, sizeof(currentpath), "%s/%s", path, dir_read->d_name);

                if (!isDir(currentpath))
                {
                    off_t current_size = calculate_file_size(currentpath);
                    pthread_mutex_lock(arguments->mutex);
                    arguments->size += current_size;
                    pthread_mutex_unlock(arguments->mutex);
                }
                else
                {
                    off_t current_size = calculate_file_size(currentpath);

                    pthread_mutex_lock(arguments->mutex);
                    //could have made a local size and just add to argument->size only once
                    //this would save some locks and would optimize the code a little. 
                    arguments->size += current_size;
                    enqueue(queue, create_task_node(currentpath));
                    pthread_cond_signal(arguments->condition);
                    pthread_mutex_unlock(arguments->mutex);
                }
            }

            free_task_node(task);
            if(closedir(directory) == -1){
                perror("closedir");
                pthread_mutex_lock(arguments->mutex);
                arguments->exitcode = 1;
                pthread_mutex_unlock(arguments->mutex);
            }
            
        }
        else
        {
            fprintf(stderr, "cannot read dir %s Permission denied\n", path);
            perror("access");
            pthread_mutex_lock(arguments->mutex);
            arguments->exitcode = 1;
            pthread_mutex_unlock(arguments->mutex);
        }
    }

    remove_working_thread(args);

}

int isDir(const char *path)
{
    struct stat dir_stat;
    if (lstat(path, &dir_stat) == -1)
    {
        perror("lstat path failed");
        exit(EXIT_FAILURE);
    }

    return S_ISDIR(dir_stat.st_mode);
}

off_t calculate_file_size(const char *file_path)
{
    struct stat file_stat;

    if (lstat(file_path, &file_stat) == -1)
    {
        perror("lstat");
        exit(EXIT_FAILURE); 
    }

    return file_stat.st_blocks;
}

int no_threads_working(ThreadArgs *arguments)
{
    int val = arguments->current_threads;    
    return val == 0;
}

off_t calculate_directory_size(const char *dir_path, int *exit_code)
{
    off_t total_size = 0;

    struct stat dir_stat;
    if (lstat(dir_path, &dir_stat) == -1)
    {
        perror("lstat");
        *exit_code = 1;
        return 0;
    }

    total_size += dir_stat.st_blocks;

    DIR *dir = opendir(dir_path);
    if (!dir)
    {
        perror("opendir");
        *exit_code = 1;
        return total_size;
    }

    struct dirent *entry;

    while ((entry = readdir(dir)))
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        struct stat entry_stat;
        char entry_path[PATH_MAX];
        snprintf(entry_path, PATH_MAX, "%s/%s", dir_path, entry->d_name);

        if (lstat(entry_path, &entry_stat) == -1)
        {
            perror("lstat");
            *exit_code = 1;

            continue;
        }

        if (S_ISREG(entry_stat.st_mode))
        {
            total_size += entry_stat.st_blocks;
        }
        else if (S_ISDIR(entry_stat.st_mode))
        {
            total_size += calculate_directory_size(entry_path, exit_code);
        }
    }

    if(closedir(dir) == -1){
        perror("closedir");
        exit(EXIT_FAILURE);
    }
    return total_size;
}   

ThreadArgs *create_thread_args(char *path)
{
    ThreadArgs *args = malloc(sizeof(ThreadArgs));
    if(args == NULL){
        fprintf(stderr, "Malloc failed");
        return NULL;
    }

    args->mutex = malloc(sizeof(pthread_mutex_t));
    if(args->mutex == NULL){
        fprintf(stderr,"Malloc failed\n");
        return NULL;
    }

    args->condition = malloc(sizeof(pthread_cond_t));
    if(args->condition == NULL){
        fprintf(stderr,"Malloc failed\n");
        return NULL;
    }

    pthread_mutex_init(args->mutex, NULL);
    pthread_cond_init(args->condition, NULL);

    args->size = 0;
    args->exitcode = 0;
    args->current_threads = 0;

    args->queue = create_TaskQueue();
    if(args->queue == NULL){
        fprintf(stderr,"creating queue failed\n");
        pthread_cond_destroy(args->condition);
        pthread_mutex_destroy(args->mutex);
        free(args->condition);
        free(args->mutex);
        free_thread_args(args);
        return NULL;
    }

    task_node *taskNode = create_task_node(path);
    if(taskNode == NULL){
        fprintf(stderr, "Task node creation failed\n");
    }

    enqueue(args->queue, taskNode);
    return args;
}

void free_thread_args(ThreadArgs *args)
{
    pthread_mutex_destroy(args->mutex);
    pthread_cond_destroy(args->condition);

    free_task_queue(args->queue);
    free(args->mutex);
    free(args->condition);

    free(args);
}

void add_working_thread(ThreadArgs *args)
{
    args->current_threads++;
}

void remove_working_thread(ThreadArgs *args)
{
    pthread_mutex_lock(args->mutex);
    args->current_threads--;
    pthread_mutex_unlock(args->mutex);
}

int safe_isempty(TaskQueue *queue, ThreadArgs *args)
{   
    pthread_mutex_lock(args->mutex);
    int val = isempty(queue);

    return val;
}