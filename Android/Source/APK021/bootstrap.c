#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <android/log.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "RiptideBoot", __VA_ARGS__)

__attribute__((visibility("default")))
int SDL_main(int argc, char **argv) {
    LOG("Android021 bootstrap entered");

    if (argc < 3) {
        LOG("Missing Android startup paths");
        return 1;
    }

    const char *files = argv[1];
    const char *libs = argv[2];

    char logpath[4096];
    char libpath[4096];

    snprintf(logpath, sizeof(logpath),
             "%s/Engine021.log", files);

    int fd = open(logpath, O_WRONLY | O_CREAT | O_TRUNC, 0600);

    if (fd < 0) {
        LOG("Cannot create engine log");
        return 2;
    }

    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);
    if (fd > 2) close(fd);

    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    printf("[BOOT021] Native bootstrap entered\n");
    printf("[FILES] %s\n", files);
    printf("[LIBS] %s\n", libs);

    setenv("HOME", files, 1);
    setenv("XDG_DATA_HOME", files, 1);
    setenv("XDG_CONFIG_HOME", files, 1);
    setenv("XDG_CACHE_HOME", files, 1);

    if (chdir(files) != 0) {
        perror("chdir");
        return 3;
    }

    snprintf(libpath, sizeof(libpath),
             "%s/libRiptide.so", libs);

    printf("[LOAD] %s\n", libpath);

    void *handle = dlopen(libpath, RTLD_NOW | RTLD_GLOBAL);

    if (!handle) {
        printf("[FAIL] dlopen: %s\n", dlerror());
        return 4;
    }

    printf("[PASS] Original ARM64 engine loaded\n");

    dlerror();
    int (*entry)(int, char **) =
        (int (*)(int, char **))dlsym(handle, "main");

    if (!entry) {
        printf("[FAIL] dlsym: %s\n", dlerror());
        return 5;
    }

    argv[2] = "Riptide";

    for (int i = 2; i < argc; ++i)
        printf("[ARG] %s\n", argv[i]);

    printf("[CALL] Original Riptide main()\n");
    LOG("Calling original Riptide main");

    int result = entry(argc - 2, argv + 2);

    printf("[ENGINE RETURN] %d\n", result);
    LOG("Original engine returned %d", result);

    fflush(NULL);
    return result;
}
