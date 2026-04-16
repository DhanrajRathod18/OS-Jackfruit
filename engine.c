#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>

#define MAX 10
#define PIPE "/tmp/engine_pipe"

struct container {
    char id[20];
    pid_t pid;
};

struct container containers[MAX];
int count = 0;

// Start container
void start_container(char *id) {

    // 🚫 Prevent duplicate containers
    for (int i = 0; i < count; i++) {
        if (strcmp(containers[i].id, id) == 0) {
            printf("Container %s already exists\n", id);
            return;
        }
    }

    pid_t pid = fork();

    if (pid == 0) {
        // Child process
        char filename[50];
        sprintf(filename, "%s.log", id);

        FILE *fp = fopen(filename, "a");

        while (1) {
            fprintf(fp, "Container %s running (PID: %d)\n", id, getpid());
            fflush(fp);
            sleep(3);
        }
    } 
    else if (pid > 0) {
        strcpy(containers[count].id, id);
        containers[count].pid = pid;
        count++;

        printf("Started container %s with PID %d\n", id, pid);
    } 
    else {
        perror("Fork failed");
    }
}

// Stop container
void stop_container(char *id) {
    for (int i = 0; i < count; i++) {
        if (strcmp(containers[i].id, id) == 0) {
            kill(containers[i].pid, SIGKILL);
            printf("Stopped container %s\n", id);
            return;
        }
    }
    printf("Container not found\n");
}

// List containers
void list_containers() {
    printf("ID\tPID\n");
    for (int i = 0; i < count; i++) {
        printf("%s\t%d\n", containers[i].id, containers[i].pid);
    }
}

// Show logs
void show_logs(char *id) {
    char filename[50];
    sprintf(filename, "%s.log", id);

    FILE *fp = fopen(filename, "r");

    if (fp == NULL) {
        printf("No logs found for %s\n", id);
        return;
    }

    char line[200];
    while (fgets(line, sizeof(line), fp)) {
        printf("%s", line);
    }

    fclose(fp);
}

int main(int argc, char *argv[]) {

    // SUPERVISOR MODE
    if (argc >= 2 && strcmp(argv[1], "supervisor") == 0) {

        printf("Supervisor started...\n");

        mkfifo(PIPE, 0666);

        int fd;
        char buffer[100];

        while (1) {
            fd = open(PIPE, O_RDONLY);
            read(fd, buffer, sizeof(buffer));
            close(fd);

            if (strncmp(buffer, "start", 5) == 0) {
                char id[20];
                sscanf(buffer, "start %s", id);
                start_container(id);
            }
            else if (strncmp(buffer, "stop", 4) == 0) {
                char id[20];
                sscanf(buffer, "stop %s", id);
                stop_container(id);
            }
            else if (strncmp(buffer, "ps", 2) == 0) {
                list_containers();
            }
            else if (strncmp(buffer, "logs", 4) == 0) {
                char id[20];
                sscanf(buffer, "logs %s", id);
                show_logs(id);
            }
        }
    }

    // CLIENT MODE
    else {
        int fd = open(PIPE, O_WRONLY);

        if (fd == -1) {
            printf("Error: Supervisor not running\n");
            return 1;
        }

        char command[100] = "";

        for (int i = 1; i < argc; i++) {
            strcat(command, argv[i]);
            strcat(command, " ");
        }

        write(fd, command, strlen(command) + 1);
        close(fd);
    }

    return 0;
}