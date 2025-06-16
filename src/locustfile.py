from locust import HttpUser, task, between

class WebsiteUser(HttpUser):
    # Задержка между задачами от 1 до 3 секунд
    wait_time = between(1, 3)

    @task(1)
    def load_home_page(self):
        """Тест для главной страницы"""
        self.client.get("/")  # GET-запрос на главную страницу

    @task(3)
    def load_large_image(self):
        """Тест для загрузки большой картинки"""
        self.client.get("/img/1.jpg")  # GET-запрос на картинку

    @task(2)
    def parallel_requests(self):
        """Тест для параллельных легких и тяжелых запросов"""
        # Одновременно отправляем запросы на главную страницу и на картинку
        self.client.get("/")
        self.client.get("/img/1.jpg")
