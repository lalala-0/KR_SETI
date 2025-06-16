#include "logger.h"

void log_message(LogLevel level, const char* format, ...) {
    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);

    // Уровень логирования из конфигурации
    LogLevel current_log_level = LOG_LEVEL;

    // Если уровень логирования сообщения ниже текущего, не выводим его
    if (level > current_log_level) { return; }

    // Открываем файл лога
    FILE* log_file = fopen(LOG_FILE, "a");
    if (log_file == NULL) {
        perror("Error opening log file\n");
        return;
    }

    // Форматируем время в строку
    char time_str[50];
    strftime(time_str, sizeof(time_str), "[%Y-%m-%d %H:%M:%S]", timeinfo);

    // Начинаем обработку переменных аргументов
    va_list args;
    va_start(args, format);

    // Печатаем время в лог
    fprintf(log_file, "%s ", time_str);

    // В зависимости от уровня логирования, выводим соответствующий префикс
    switch (level) {
        case LOG_DEBUG:
            fprintf(log_file, "\n[DEBUG] ");
        break;
        case LOG_INFO:
            fprintf(log_file, "\n[INFO] ");
        break;
        case LOG_WARNING:
            fprintf(log_file, "\n[WARNING] ");
        break;
        case LOG_ERROR:
            fprintf(log_file, "\n[ERROR] ");
        break;
    }

    // Выводим само сообщение
    vfprintf(log_file, format, args);

    // Закрываем переменные аргументы и файл
    va_end(args);
    fclose(log_file);
}
