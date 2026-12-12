#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define PROTOCOL_VERSION "clipboard-picker-v2"

static int socket_path(char *path, size_t size) {
    const char *override = getenv("CLIPBOARD_PICKER_SOCKET");
    if (override && *override) {
        if (snprintf(path, size, "%s", override) >= (int)size) return 0;
    } else if (snprintf(path, size, "/tmp/clipboard-picker-%u.sock", (unsigned)getuid()) >= (int)size) {
        return 0;
    }
    return 1;
}

static int send_command(const char *path, const char *command, char *reply, size_t reply_size) {
    struct sockaddr_un address = { .sun_family = AF_UNIX };
    if (snprintf(address.sun_path, sizeof address.sun_path, "%s", path) >= (int)sizeof address.sun_path)
        return -1;
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    if (connect(fd, (struct sockaddr *)&address, sizeof address) < 0) {
        close(fd);
        return -1;
    }
    size_t length = strlen(command);
    size_t sent = 0;
    while (sent < length) {
        ssize_t written = write(fd, command + sent, length - sent);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) {
            close(fd);
            return -1;
        }
        sent += (size_t)written;
    }
    ssize_t received = 0;
    if (reply && reply_size > 0) {
        size_t total = 0;
        while (total < reply_size - 1) {
            ssize_t count = read(fd, reply + total, reply_size - 1 - total);
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) break;
            total += (size_t)count;
        }
        received = (ssize_t)total;
        reply[total] = '\0';
    }
    close(fd);
    return (int)received;
}

static int is_picker_process(const char *proc_entry) {
    char proc_path[64], command_line[4096];
    struct stat metadata;
    if (snprintf(proc_path, sizeof proc_path, "/proc/%s", proc_entry) >= (int)sizeof proc_path)
        return 0;
    if (stat(proc_path, &metadata) < 0 || metadata.st_uid != getuid()) return 0;
    if (snprintf(proc_path, sizeof proc_path, "/proc/%s/cmdline", proc_entry) >= (int)sizeof proc_path)
        return 0;
    FILE *file = fopen(proc_path, "r");
    if (!file) return 0;
    size_t length = fread(command_line, 1, sizeof command_line - 1, file);
    fclose(file);
    if (!length) return 0;
    command_line[length] = '\0';
    for (char *argument = command_line; argument < command_line + length;) {
        size_t argument_length = strnlen(argument, (size_t)(command_line + length - argument));
        const char *name = strrchr(argument, '/');
        name = name ? name + 1 : argument;
        if (strcmp(name, "clipboard-menu") == 0) return 1;
        argument += argument_length + 1;
    }
    return 0;
}

static void stop_stale_picker(void) {
    DIR *proc = opendir("/proc");
    if (!proc) return;
    struct dirent *entry;
    while ((entry = readdir(proc))) {
        char *end = NULL;
        (void)strtol(entry->d_name, &end, 10);
        if (!end || *end || end == entry->d_name) continue;
        if (is_picker_process(entry->d_name))
            (void)kill((pid_t)strtol(entry->d_name, NULL, 10), SIGTERM);
    }
    closedir(proc);
}

static int start_picker(const char *path) {
    char menu[PATH_MAX];
    const char *override = getenv("CLIPBOARD_PICKER_MENU");
    if (override && *override) {
        if (snprintf(menu, sizeof menu, "%s", override) >= (int)sizeof menu) return 0;
    } else {
        const char *home = getenv("HOME");
        if (!home || !*home || snprintf(menu, sizeof menu, "%s/.local/bin/clipboard-menu", home) >= (int)sizeof menu)
            return 0;
    }
    (void)unlink(path);
    pid_t child = fork();
    if (child < 0) return 0;
    if (child == 0) {
        (void)setsid();
        execl(menu, menu, "--daemon", (char *)NULL);
        _exit(127);
    }
    for (int attempt = 0; attempt < 50; attempt++) {
        char reply[64];
        if (send_command(path, "ping", reply, sizeof reply) > 0 &&
            strcmp(reply, PROTOCOL_VERSION) == 0)
            return send_command(path, "toggle", NULL, 0) >= 0;
        struct timespec delay = { .tv_sec = 0, .tv_nsec = 100000000 };
        nanosleep(&delay, NULL);
    }
    return 0;
}

int main(void) {
    char path[sizeof(((struct sockaddr_un *)0)->sun_path)];
    if (!socket_path(path, sizeof path)) return 1;
    char lock_path[sizeof path + 16];
    if (snprintf(lock_path, sizeof lock_path, "%s.v2.lock", path) >= (int)sizeof lock_path)
        return 1;
    int lock = open(lock_path, O_CREAT | O_RDWR, 0600);
    if (lock < 0 || flock(lock, LOCK_EX) < 0) {
        if (lock >= 0) close(lock);
        return 1;
    }
    if (fcntl(lock, F_SETFD, FD_CLOEXEC) < 0) {
        close(lock);
        return 1;
    }

    char reply[64];
    int version_length = send_command(path, "ping", reply, sizeof reply);
    int result;
    if (version_length > 0 && strcmp(reply, PROTOCOL_VERSION) == 0) {
        result = send_command(path, "toggle", NULL, 0) >= 0 ? 0 : 1;
    } else {
        stop_stale_picker();
        struct timespec delay = { .tv_sec = 0, .tv_nsec = 100000000 };
        nanosleep(&delay, NULL);
        result = start_picker(path) ? 0 : 1;
    }
    close(lock);
    return result;
}
