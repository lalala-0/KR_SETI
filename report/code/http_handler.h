#ifndef __HTTP_HANDLER_H__
#define __HTTP_HANDLER_H__

#include <sys/socket.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <limits.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <fcntl.h> // Для O_RDONLY
#include <unistd.h> // Для close
#include <errno.h> // Для errno
#include <string.h> // Для strerror
#include <dirent.h> // Для работы с директориями
#include <stdio.h>  // Для sprintf
#include <stdlib.h> // Для realpath

#include "logger.h"
#include "http_utils.h"

#define FORBIDDEN               403
#define NOT_FOUND               404
#define METHOD_NOT_ALLOWED      405
#define MAX_CLIENTS             1000

#define STATIC_ROOT             "/mnt/d/KR_SETI/static"

// Перечисление для типов запросов
typedef enum {
    REQUEST_TYPE_UNKNOWN = 0,
    REQUEST_TYPE_FILE = 1,
    REQUEST_TYPE_DIR = 2
} RequestType;

// Структура для данных клиента
struct client_data {
    int fd;          // Сокет клиента
    RequestType request_type;  // Тип запроса клиента
    // Union для дополнительных полей в зависимости от типа запроса
    union {
        struct {
            int file_fd;     // Дескриптор файла, если файл передается клиенту
        } file_data;

        struct {
            char* current_path;
            char* directory_path;
        } dir_data;
    };
};


void send_directory_listing(struct client_data *client);
int init_directory_listing(struct client_data* client, const char* path, const char* full_path);

void handle_client_request(struct client_data *client);

int begin_send_file(struct client_data *client, const char *full_path);

void send_error(int client_socket, int status_code);

#endif // __HTTP_HANDLER_H__
