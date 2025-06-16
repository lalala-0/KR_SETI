#ifndef __SERVER_H__
#define __SERVER_H__

#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>

#include "http_handler.h"
#include "logger.h"

#define PORT            8080
#define NUM_CHILDREN    5
#define CHUNK_SIZE 1024  // Размер блока данных для отправки

void run_child_process(int server_socket);
void start_server();

int create_server_socket();
void setup_server_address(struct sockaddr_in *server_addr);
void bind_server_socket(int server_socket, struct sockaddr_in *server_addr);
void start_listening(int server_socket);
#endif // __SERVER_H__
