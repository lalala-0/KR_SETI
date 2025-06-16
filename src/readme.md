hostname -I
http://172.30.88.221:8080/index.html

gcc main.c server.c server.h http_handler.c http_handler.h logger.c logger.h http_utils.c http_utils.h
prefork + select()

curl -I http://localhost:8080/img
curl -v http://localhost:8080/img
