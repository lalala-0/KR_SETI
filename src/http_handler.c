#include "http_handler.h"

void handle_client_request(struct client_data *client) {
    char buffer[1024];
    char method[10], path[PATH_MAX], protocol[10];

    // Получение запроса
    if (recv(client->fd, buffer, sizeof(buffer), 0) <= 0) {
        log_message(LOG_ERROR, "Client %d: Receive failed", client->fd);
        return;
    }

    // Парсинг запроса
    sscanf(buffer, "%s %s %s", method, path, protocol);
    log_message(LOG_INFO, "Client %d: Request - %s %s %s", client->fd, method, path, protocol);

    // Поддерживаются только GET и HEAD запросы
    if (strcmp(method, "GET") != 0 && strcmp(method, "HEAD") != 0) {
        log_message(LOG_WARNING, "Client %d: Method not allowed - %s", client->fd, method);
        send_error(client->fd, METHOD_NOT_ALLOWED);
        return;
    }

    // Строим полный путь
    char full_path[PATH_MAX];
    sprintf(full_path, "%s%s", STATIC_ROOT, path);

    // Защита от несанкционированного доступа
    char resolved_path[PATH_MAX];
    if (realpath(full_path, resolved_path) == NULL || strncmp(resolved_path, STATIC_ROOT, strlen(STATIC_ROOT)) != 0) {
        log_message(LOG_WARNING, "Client %d: Access denied - %s", client->fd, path);
        send_error(client->fd, NOT_FOUND);
        return;
    }

    if (strcmp(path, "/") == 0) {
        strcat(full_path, "index.html");
    }

    struct stat path_stat;
    // Если это директория, отправляем список файлов
    if (stat(full_path, &path_stat) == 0 && S_ISDIR(path_stat.st_mode)) {
        log_message(LOG_INFO, "Client %d: Directory listing requested - %s", client->fd, path);
        init_directory_listing(client, path, full_path);
    } else {
        log_message(LOG_INFO, "Client %d: File requested - %s", client->fd, full_path);
        begin_send_file(client, full_path);
    }
}

// Функция для инициализации данных для запроса каталога
int init_directory_listing(struct client_data* client, const char* path, const char* full_path) {
    if (!client || !path || !full_path) {
        fprintf(stderr, "Invalid arguments to init_directory_listing\n");
        return -1; // Ошибка из-за неверных аргументов
    }

    if (path[strlen(path) - 1] != '/') strcat(path, "/");

    // Устанавливаем тип запроса
    client->request_type = REQUEST_TYPE_DIR;

    // Выделяем память и копируем пути
    client->dir_data.current_path = strdup(path);
    client->dir_data.directory_path = strdup(full_path);

    if (!client->dir_data.current_path || !client->dir_data.directory_path) {
        log_message(LOG_INFO, "Memory allocation failed in init_directory_listing\n");

        // Освобождаем память, если выделение частично прошло
        free(client->dir_data.current_path);
        free(client->dir_data.directory_path);

        client->dir_data.current_path = NULL;
        client->dir_data.directory_path = NULL;

        return -1; // Ошибка из-за нехватки памяти
    }

    return 0; // Успешная инициализация
}

void send_directory_listing(struct client_data *client) {
    DIR* directory = opendir(client->dir_data.directory_path);
    if (directory == NULL) {
        send_error(client->fd, NOT_FOUND);
        return;
    }

    // Подготовка заголовков ответа
    char headers[1024];
    sprintf(headers, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n");
    send(client->fd, headers, strlen(headers), 0);

    // Формирование HTML-страницы с содержимым директории
    char buffer[1024];
    sprintf(buffer, "<html><head><title>Directory %s</title></head><body><h1>Directory %s</h1><ul>", client->dir_data.current_path, client->dir_data.current_path);

    struct dirent* dir_entry;
    while ((dir_entry = readdir(directory)) != NULL) {
        if (strcmp(dir_entry->d_name, ".") == 0) { continue; }

        char full_entry_path[255];
        sprintf(full_entry_path, "%s/%s", client->dir_data.directory_path, dir_entry->d_name);

        struct stat path_stat;
        if (stat(full_entry_path, &path_stat) == 0 && S_ISDIR(path_stat.st_mode)) {
            sprintf(buffer + strlen(buffer), "<li><a href=\"%s%s/\">%s/</a></li>", client->dir_data.current_path, dir_entry->d_name, dir_entry->d_name);
        }
        else {
            sprintf(buffer + strlen(buffer), "<li><a href=\"%s%s\">%s</a></li>", client->dir_data.current_path, dir_entry->d_name, dir_entry->d_name);
        }
    }

    strcat(buffer, "</ul></body></html>");

    // Отправка содержимого HTML-страницы с содержимым директории
    send(client->fd, buffer, strlen(buffer), 0);

    closedir(directory);
}

int begin_send_file(struct client_data *client, const char *full_path) {
    client->request_type = REQUEST_TYPE_FILE;
    client->file_data.file_fd = open(full_path, O_RDONLY);
    if (client->file_data.file_fd == -1) {
        printf("Error opening file: %s\n", strerror(errno));
        send_error(client->fd, 500);
        close(client);
        return -1;
    }
    //printf("File set for client socket %d\n", client->fd);

    const char* content_type = get_content_type(full_path);

    // Отправляем HTTP заголовки, указывая на использование chunked encoding
    char headers[1024];
    snprintf(headers, sizeof(headers),
             "HTTP/1.1 200 OK\r\n"
             "Transfer-Encoding: chunked\r\n"
             "Content-Type: %s\r\n\r\n", content_type);
    ssize_t bytes_sent = send(client->fd, headers, strlen(headers), 0);
    if (bytes_sent < 0) {
        perror("Error sending HTTP headers");
        close(client->fd);
        return -1;
    }
    return 0;
}

void send_error(int client_socket, int status_code) {
    char response[1024];
    sprintf(response, "HTTP/1.1 %d\r\nContent-Length: 0\r\nContent-Type: text/html\r\n\r\n", status_code);
    send(client_socket, response, strlen(response), 0);
    log_message(LOG_ERROR, "Client %d: Error response - %d", client_socket, status_code);
}
