# Название итогового исполнимого файла
TARGET = a.out

# Правила сборки
$(TARGET):
	gcc main.c server.c server.h http_handler.c http_handler.h logger.c logger.h http_utils.c http_utils.h

# Очистка временных файлов
clean:
	rm -f *.o *.gch

# Правило для создания заголовочных кэшированных файлов
%.h.gch: %.h
	$(CC) $(CFLAGS) -o $@ -c $<

# Правило для запуска
run: $(TARGET)
	./$(TARGET)
