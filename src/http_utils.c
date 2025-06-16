#include "http_utils.h"
#include <string.h>
#include <stdio.h>

void send_headers(int client_socket, const char* status, const char* content_type, long content_length) {
    char headers[1024];
    sprintf(headers, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %ld\r\n\r\n", status, content_type, content_length);
    send(client_socket, headers, strlen(headers), 0);
}

const char* get_content_type(const char* file_path) {
    const char* ext = strrchr(file_path, '.');
    if (!ext) return "text/plain";

    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".swf") == 0) return "application/x-shockwave-flash";
    if (strcmp(ext, ".gif") == 0) return "image/gif";
	if (strcmp(ext, ".txt") == 0) return "text/plain";

    return "application/octet-stream";  // Default for unknown file types
}
