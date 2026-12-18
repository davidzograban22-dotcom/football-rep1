#include "httplib.h"
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <mutex>

// Структуры данных
struct Player {
    std::string name;
    std::string club;
    std::string position;
};

// Имитация базы данных в памяти
std::map<std::string, std::string> users = {{"admin", "1234"}}; // Логин -> Пароль
std::map<std::string, std::string> sessions; // Токен сессии -> Логин
std::vector<Player> repository = {
    {"Роберт Левандовский", "Барселона", "Нападающий"},
    {"Килиан Мбаппе", "Реал Мадрид", "Нападающий"},
    {"Джуд Беллингем", "Реал Мадрид", "Полузащитник"}
};
std::mutex db_mutex;

// Функция для получения текущего пользователя по Cookie
std::string get_current_user(const httplib::Request& req) {
    if (req.has_header("Cookie")) {
        std::string cookie = req.get_header_value("Cookie");
        size_t pos = cookie.find("session=");
        if (pos != std::string::npos) {
            std::string token = cookie.substr(pos + 8);
            size_t end = token.find(";");
            if (end != std::string::npos) token = token.substr(0, end);
            
            std::lock_guard<std::mutex> lock(db_mutex);
            if (sessions.count(token)) {
                return sessions[token];
            }
        }
    }
    return "";
}

// Базовый HTML-шаблон
std::string render_page(const std::string& title, const std::string& content) {
    return R"(<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <title>)" + title + R"(</title>
    <style>
        body { font-family: Arial, sans-serif; background: #f0f4f8; margin: 0; padding: 20px; }
        .container { max-width: 800px; margin: 0 auto; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 5px rgba(0,0,0,0.1); }
        h1, h2 { color: #1b5e20; }
        input, button { padding: 10px; margin: 5px 0; border-radius: 4px; border: 1px solid #ccc; }
        button { background: #2e7d32; color: white; border: none; cursor: pointer; }
        button:hover { background: #1b5e20; }
        table { width: 100%; border-collapse: collapse; margin-top: 20px; }
        th, td { border: 1px solid #ddd; padding: 10px; text-align: left; }
        th { background: #e8f5e9; }
        .nav { margin-bottom: 20px; padding-bottom: 10px; border-bottom: 1px solid #eee; }
        .nav a { margin-right: 15px; text-decoration: none; color: #2e7d32; font-weight: bold; }
    </style>
</head>
<body>
    <div class="container">
        <h1>⚽ Футбольный Репозиторий</h1>
        )" + content + R"(
    </div>
</body>
</html>)";
}

int main() {
    httplib::Server svr;

    // Главная страница (Репозиторий)
    svr.Get("/", [](const httplib::Request& req, httplib::Response& res) {
        std::string user = get_current_user(req);
        if (user.empty()) {
            res.set_redirect("/login");
            return;
        }

        std::string html = "<div class='nav'>Привет, <b>" + user + "</b>! | <a href='/logout'>Выйти</a></div>";
        html += "<h2>Добавить игрока в базу</h2>";
        html += R"(
            <form action="/add" method="POST">
                <input type="text" name="name" placeholder="Имя игрока" required>
                <input type="text" name="club" placeholder="Клуб" required>
                <input type="text" name="position" placeholder="Позиция" required>
                <button type="submit">Добавить</button>
            </form>
            <h2>База игроков</h2>
            <table>
                <tr><th>Имя</th><th>Клуб</th><th>Позиция</th></tr>
        )";

        {
            std::lock_guard<std::mutex> lock(db_mutex);
            for (const auto& p : repository) {
                html += "<tr><td>" + p.name + "</td><td>" + p.club + "</td><td>" + p.position + "</td></tr>";
            }
        }
        html += "</table>";
        res.set_content(render_page("Главная - Футбольный репозиторий", html), "text/html");
    });

    // Страница входа
    svr.Get("/login", [](const httplib::Request&, httplib::Response& res) {
        std::string html = R"(
            <h2>Вход в систему</h2>
            <form action="/login" method="POST">
                <input type="text" name="login" placeholder="Логин" required><br>
                <input type="password" name="password" placeholder="Пароль" required><br>
                <button type="submit">Войти</button>
            </form>
            <p>Нет аккаунта? <a href="/register">Зарегистрироваться</a></p>
            <p><small>Тестовый доступ: логин <b>admin</b>, пароль <b>1234</b></small></p>
        )";
        res.set_content(render_page("Вход", html), "text/html");
    });

    // Обработка входа
    svr.Post("/login", [](const httplib::Request& req, httplib::Response& res) {
        auto login = req.get_param_value("login");
        auto password = req.get_param_value("password");

        std::lock_guard<std::mutex> lock(db_mutex);
        if (users.count(login) && users[login] == password) {
            std::string token = login + "_token_" + std::to_string(rand());
            sessions[token] = login;
            res.set_header("Set-Cookie", "session=" + token + "; Path=/");
            res.set_redirect("/");
        } else {
            res.set_content(render_page("Ошибка", "<p>Неверный логин или пароль! <a href='/login'>Назад</a></p>"), "text/html");
        }
    });

    // Страница регистрации
    svr.Get("/register", [](const httplib::Request&, httplib::Response& res) {
        std::string html = R"(
            <h2>Регистрация</h2>
            <form action="/register" method="POST">
                <input type="text" name="login" placeholder="Придумайте логин" required><br>
                <input type="password" name="password" placeholder="Придумайте пароль" required><br>
                <button type="submit">Создать аккаунт</button>
            </form>
            <p>Уже есть аккаунт? <a href="/login">Войти</a></p>
        )";
        res.set_content(render_page("Регистрация", html), "text/html");
    });

    // Обработка регистрации
    svr.Post("/register", [](const httplib::Request& req, httplib::Response& res) {
        auto login = req.get_param_value("login");
        auto password = req.get_param_value("password");

        std::lock_guard<std::mutex> lock(db_mutex);
        if (users.count(login)) {
            res.set_content(render_page("Ошибка", "<p>Такой логин уже занят! <a href='/register'>Назад</a></p>"), "text/html");
        } else {
            users[login] = password;
            res.set_redirect("/login");
        }
    });

    // Добавление игрока в репозиторий
    svr.Post("/add", [](const httplib::Request& req, httplib::Response& res) {
        if (get_current_user(req).empty()) {
            res.set_redirect("/login");
            return;
        }
        Player p{
            req.get_param_value("name"),
            req.get_param_value("club"),
            req.get_param_value("position")
        };
        if (!p.name.empty() && !p.club.empty()) {
            std::lock_guard<std::mutex> lock(db_mutex);
            repository.push_back(p);
        }
        res.set_redirect("/");
    });

    // Выход
    svr.Get("/logout", [](const httplib::Request&, httplib::Response& res) {
        res.set_header("Set-Cookie", "session=; Path=/; Max-Age=0");
        res.set_redirect("/login");
    });

    std::cout << "Сервер запущен! Откройте в браузере: http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);
    return 0;
}
