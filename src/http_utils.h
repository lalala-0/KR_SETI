#ifndef HTTP_UTILS_H
#define HTTP_UTILS_H

void send_headers(int client_socket, const char* status, const char* content_type, long content_length);
const char* get_content_type(const char* file_path);

#endif
