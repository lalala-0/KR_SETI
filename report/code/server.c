#include "server.h"
#include "logger.h"  // Подключаем файл с функцией логирования

void run_child_process(int server_socket) {
    struct client_data client_sockets[MAX_CLIENTS] = { 0 }; // Массив структур для клиентов
    fd_set read_fds, write_fds;
    int max_fd = server_socket;

    log_message(LOG_INFO, "Child process started. Waiting for client connections...\n");

    while (1) {
        FD_ZERO(&read_fds);
        FD_ZERO(&write_fds);

        FD_SET(server_socket, &read_fds);  // Для прослушивания новых подключений

        // Добавляем все активные клиентские сокеты в read_fds и write_fds
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (client_sockets[i].fd > 0) {
                FD_SET(client_sockets[i].fd, &read_fds);  // Чтение данных от клиента
                FD_SET(client_sockets[i].fd, &write_fds); // Запись данных клиенту
                if (client_sockets[i].fd > max_fd) {
                    max_fd = client_sockets[i].fd;
                }
            }
        }

        int activity = select(max_fd + 1, &read_fds, &write_fds, NULL, NULL);
        if (activity < 0) {
            log_message(LOG_ERROR, "Select error: %s\n", strerror(errno));
            exit(EXIT_FAILURE);
        }

        // Проверка на новое подключение
        if (FD_ISSET(server_socket, &read_fds)) {
            log_message(LOG_INFO, "New connection request received.\n");
            handle_new_connection(server_socket, client_sockets);  // Обработка нового подключения
        }

        // Обработка запросов от клиентов
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (client_sockets[i].fd > 0 && FD_ISSET(client_sockets[i].fd, &write_fds)) {
                switch (client_sockets[i].request_type) {
            		case REQUEST_TYPE_FILE:
               			// Обработка запроса на запись для клиента
                        if (handle_client_write(&client_sockets[i]) < 0) {
                    		close_client(&client_sockets[i]);
                		}
                		break;

            		case REQUEST_TYPE_DIR:
                		send_directory_listing(&client_sockets[i]);
                    	close_client(&client_sockets[i]);
                		break;
        		}
            }
        }
    }
}

void start_server() {
    int server_socket;
    struct sockaddr_in server_addr;

    log_message(LOG_INFO, "Starting server...\n");

    server_socket = create_server_socket();
    setup_server_address(&server_addr);
    bind_server_socket(server_socket, &server_addr);
    start_listening(server_socket);

    log_message(LOG_INFO, "Server started and listening on port %d\n", PORT);

    for (int i = 0; i < NUM_CHILDREN; ++i) {
        pid_t pid = fork();
        if (pid == 0) {
            log_message(LOG_INFO, "Child process %d started\n", getpid());
            run_child_process(server_socket);
            exit(0);
        } else if (pid < 0) {
            log_message(LOG_ERROR, "Fork failed: %s\n", strerror(errno));
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < NUM_CHILDREN; ++i) {
        wait(NULL);
    }

    log_message(LOG_INFO, "Server shutdown.\n");
}

int create_server_socket() {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        log_message(LOG_ERROR, "Socket creation failed: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }
    log_message(LOG_INFO, "Server socket created.\n");
    return server_socket;
}

void setup_server_address(struct sockaddr_in *server_addr) {
    server_addr->sin_family = AF_INET;
    server_addr->sin_addr.s_addr = INADDR_ANY;
    server_addr->sin_port = htons(PORT);
    log_message(LOG_INFO, "Server address set up.\n");
}

void bind_server_socket(int server_socket, struct sockaddr_in *server_addr) {
    if (bind(server_socket, (struct sockaddr*)server_addr, sizeof(*server_addr)) == -1) {
        log_message(LOG_ERROR, "Bind failed: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }
    log_message(LOG_INFO, "Server socket bound.\n");
}

void start_listening(int server_socket) {
    if (listen(server_socket, SOMAXCONN) == -1) {
        log_message(LOG_ERROR, "Listen failed: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }
    log_message(LOG_INFO, "Server is now listening.\n");
}

void handle_new_connection(int server_socket, struct client_data *client_sockets) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);
    if (client_socket == -1) {
        log_message(LOG_ERROR, "Accept failed: %s\n", strerror(errno));
        return;
    }

    log_message(LOG_INFO, "New client connected. Client socket: %d\n", client_socket);

    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (client_sockets[i].fd == 0) {
            client_sockets[i].fd = client_socket;
            handle_client_request(&client_sockets[i]);  // Вызов функции обработки запроса
            log_message(LOG_INFO, "Client socket %d added to the list.\n", client_socket);
            break;
        }
    }
}

int handle_client_write(struct client_data *client) {
    char buffer[CHUNK_SIZE];
    ssize_t bytes_read, bytes_written;

    // Чтение данных из файла
    bytes_read = read(client->file_data.file_fd, buffer, CHUNK_SIZE);
    if (bytes_read < 0) {
        log_message(LOG_ERROR, "Error reading from file: %s\n", strerror(errno));
        return -1;
    }

    if (bytes_read == 0) {
        // Файл полностью отправлен
        log_message(LOG_INFO, "File transfer completed\n");

        // Отправляем последний пустой чанк, чтобы сигнализировать о завершении передачи
        send(client->fd, "0\r\n\r\n", 5, 0);

        close(client->file_data.file_fd);  // Закрываем файл после завершения передачи
        client->file_data.file_fd = -1;    // Убираем дескриптор файла
        return 0;
    }

    // Формирование заголовка чанка с длиной данных
    char chunk_header[32];
    int chunk_header_len = snprintf(chunk_header, sizeof(chunk_header), "%zx\r\n", bytes_read);

    // Отправляем заголовок чанка
    ssize_t bytes_sent = send(client->fd, chunk_header, chunk_header_len, 0);
    if (bytes_sent < 0) {
        log_message(LOG_ERROR, "Error sending chunk header: %s\n", strerror(errno));
        return -1;
    }

    // Отправляем сам данные чанка
    bytes_sent = send(client->fd, buffer, bytes_read, 0);
    if (bytes_sent < 0) {
        log_message(LOG_ERROR, "Error sending chunk data: %s\n", strerror(errno));
        return -1;
    }

    // Завершаем чанк
    send(client->fd, "\r\n", 2, 0);

    log_message(LOG_INFO, "Sent %zd bytes from file\n", bytes_sent);

    // Если данные были отправлены частично, продолжаем в следующем вызове
    if (bytes_sent < bytes_read) {
        // Необходимо отправить оставшиеся данные в следующем цикле
        lseek(client->file_data.file_fd, bytes_sent, SEEK_CUR);
    }

    return 0;
}


void close_client(struct client_data *client) {
    log_message(LOG_INFO, "Closing client socket %d\n", client->fd);
    close(client->fd);
    client->fd = 0;  // Освобождаем слот клиента
}
