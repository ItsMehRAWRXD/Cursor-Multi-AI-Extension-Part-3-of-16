#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

typedef struct {
    char command[256];
    char output[4096];
    int exit_code;
} TerminalCommand;

int execute_command(const char* cmd, char* output, size_t output_size) {
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return -1;
    
    size_t total = 0;
    char buffer[256];
    
    while (fgets(buffer, sizeof(buffer), pipe) && total < output_size - 1) {
        size_t len = strlen(buffer);
        if (total + len < output_size - 1) {
            strcpy(output + total, buffer);
            total += len;
        }
    }
    
    output[total] = '\0';
    return pclose(pipe);
}

void terminal_loop() {
    char input[512];
    char output[4096];
    
    printf("\n=== Integrated Terminal ===\n");
    printf("Type 'exit' to return to IDE\n\n");
    
    while (1) {
        printf("$ ");
        if (!fgets(input, sizeof(input), stdin)) break;
        
        input[strcspn(input, "\n")] = 0;
        
        if (strcmp(input, "exit") == 0) break;
        if (strlen(input) == 0) continue;
        
        int result = execute_command(input, output, sizeof(output));
        printf("%s", output);
        
        if (result != 0) {
            printf("Command exited with code: %d\n", result);
        }
    }
}

void run_build_system(const char* project_path) {
    char cmd[512];
    char output[2048];
    
    // Try different build systems
    snprintf(cmd, sizeof(cmd), "cd %s && make", project_path);
    if (execute_command(cmd, output, sizeof(output)) == 0) {
        printf("Make build successful:\n%s\n", output);
        return;
    }
    
    snprintf(cmd, sizeof(cmd), "cd %s && gcc -o main *.c", project_path);
    if (execute_command(cmd, output, sizeof(output)) == 0) {
        printf("GCC build successful:\n%s\n", output);
        return;
    }
    
    printf("Build failed. No suitable build system found.\n");
}

void git_operations(const char* operation, const char* arg) {
    char cmd[512];
    char output[2048];
    
    if (strcmp(operation, "clone") == 0) {
        snprintf(cmd, sizeof(cmd), "git clone %s", arg);
    } else if (strcmp(operation, "status") == 0) {
        strcpy(cmd, "git status --porcelain");
    } else if (strcmp(operation, "add") == 0) {
        snprintf(cmd, sizeof(cmd), "git add %s", arg);
    } else if (strcmp(operation, "commit") == 0) {
        snprintf(cmd, sizeof(cmd), "git commit -m \"%s\"", arg);
    } else {
        printf("Unknown git operation: %s\n", operation);
        return;
    }
    
    int result = execute_command(cmd, output, sizeof(output));
    printf("Git %s:\n%s\n", operation, output);
    
    if (result != 0) {
        printf("Git operation failed with code: %d\n", result);
    }
}