![C++ Build and Tests](https://github.com/Nerphin235/rest-c/actions/workflows/ci.yml/badge.svg)
# Описание проекта (REST-API C++ RBAC)

Проект собирается **без внешних зависимостей** (кроме SQLite) и работает
на Windows, Linux и macOS

[ТЗ для индивидуального выполнения](https://github.com/mal-corp/rest-c/blob/main/src/modules/individual/README.md)

---

## Возможности

- **Многопоточность** — `httplib` обрабатывает каждый запрос в отдельном
  потоке из пула.
- **Авторизация через Bearer-токены** — с ограниченным временем жизни
  (TTL Time to Live настраивается).
- **RBAC** — Role-Based Access Control, три роли: `user`, `admin`, `owner`. Доступ к защищённым
  эндпоинтам проверяется.
- **Безопасные пароли** — соль + Secure Hash Algorithm SHA-256. В БД пароли в открытом виде
  не хранятся.
- **SQL-защита** — Structured Query Language, все запросы параметризованы через `?` (нет
  SQL-инъекций).
- **JSON** — JavaScript Object Notation все ответы возвращаются в формате JSON.
- **Единый формат ошибок** — middleware перехватывает исключения и
  стандартизирует ответы.
- **CORS** — Cross-Origin Resource Sharing, браузерные клиенты (fetch/AJAX) работают из коробки.
- **Healthcheck** — `GET /health` для мониторинга.
- **Логирование** — каждый запрос пишется в консоль и в таблицу `logs`.

---

## Структура проекта

```
REST-API/
├── .github/workflows/ci.yml                Сборка и тесты на GitHub Actions
├── CMakeLists.txt                          Сборка
├── main.cpp                                Точка входа + middleware
├── README.md                               Этот файл
├── tests/
│   └── test_variant_mine.cpp               Unit-тесты варианта (T01-T24)
└── src/
    ├── json.hpp                            Сборка JSON-ответов
    ├── crypto.hpp                          SHA-256, пароли, токены
    ├── database.hpp                        Работа с SQLite + конфиг
    │
    ├── routes/
    │   ├── auth.hpp                        8 эндпоинтов авторизации
    │   └── public.hpp                      Счётчики, история, admin-эндпоинты
    │
    ├── modules/
    │   ├── example/
    │   │   └── stats.hpp                   Демо: статистика
    │   └── individual/
    │       ├── task.hpp                    HTTP-маршруты расчёта
    │       ├── variant_mine.hpp            Показатели рыночной активности акций
    │       ├── variant_tests.hpp           Unit-тесты варианта
    │       └── README.md                   ТЗ и требования к сдаче
    │
    └── lib/
        ├── httplib.h                       Сторонний HTTP-движок
        └── sqlite_loader.hpp               Загрузчик SQLite
```


---

## Индивидуальный модуль variant_mine

Индивидуальный модуль находится в файле:

`src/modules/individual/variant_mine.hpp`

Для проверки корректности реализации подготовлены автоматизированные тесты:

`tests/test_variant_mine.cpp`

Тестовый набор включает 24 проверки (T01–T24): контрольный расчёт, сравнения с отраслевыми ориентирами и средним объёмом, границы цены и объёма, ошибки JSON и защиту от деления на ноль.

Сборка и запуск тестов

```bash
g++ -std=c++17 -I. -Wall -Wextra -Wpedantic -Werror tests/test_variant_mine.cpp -o variant_tests
./variant_tests
```

Для сборки через CMake (Windows — компилятор MSVC, Linux — gcc):

```bash
cmake -S . -B build
cmake --build build --config Debug --verbose
ctest --test-dir build -C Debug --output-on-failure
```

Ожидаемый результат: 24/24 passed. Встроенный административный маршрут `/api/v1.1/admin/run-tests` также запускает проверки варианта.

## Быстрый старт

### Windows (w64devkit)

Проект протестирован с портативным GCC-дистрибутивом
[w64devkit](https://github.com/skeeto/w64devkit/releases).

```powershell
# 1. Убедитесь, что sqlite3.dll лежит рядом с .exe, ИЛИ
#    используется встроенный winsqlite3.dll (Windows 10+).

# 2. Сборка
cd C:\wp\cpp\REST-API
Remove-Item -Recurse -Force CMakeCache.txt, CMakeFiles, build.ninja, .ninja_deps, .ninja_log, cmake_install.cmake -ErrorAction SilentlyContinue
cmake .
cmake --build .

# 3. Запуск
.\rest_server.exe
```

### Linux (Ubuntu/Debian) 
[cmake](https://cmake.org/download/).

```bash
sudo apt update
sudo apt install -y build-essential cmake sqlite3 libsqlite3-dev

cd REST-API
cmake .
cmake --build .
./rest_server
```

### macOS

```bash
xcode-select --install
brew install cmake sqlite

cd REST-API
cmake .
cmake --build .
./rest_server
```

Успешный запуск:

```
=============================================
  Server running on http://localhost:8080
  Healthcheck: http://localhost:8080/health
=============================================
```

### Стартовые пользователи

При первом запуске создаются три аккаунта:

| Логин    | Пароль   | Роль    |
|----------|----------|---------|
| `owner1` | `owner1` | owner   |
| `admin1` | `admin1` | admin   |
| `user1`  | `user1`  | user    |


### Web-коллекция для тестирования и работы: `frontend\index.html`

---

## Безопасность

| Механизм | Реализация |
|----------|-----------|
| Хеширование паролей | Соль + SHA-256 (`<salt>$<hash>`) |
| Генерация токенов | `std::mt19937_64` + `std::random_device` |
| SQL-инъекции | Все запросы параметризованы через `?` |
| JSON-инъекции | Все строки проходят через `jesc()` |
| RBAC | Проверка роли в защищённых эндпоинтах |
| TTL токена | Сессии истекают через `TOKEN_TTL_SECONDS` |
| Многопоточность | Мьютекс `db_lock` на всех запросах к БД |
| Размер запроса | Ограничение 1 МБ в `main.cpp` |

**Для продакшена дополнительно:**
- Использовать PBKDF2/bcrypt/argon2 вместо SHA-256.
- Настроить HTTPS (TLS).
- Разрешить CORS не для `*`, а для конкретных доменов.
- Ограничить rate-limit по IP.

---


## Тестирование

### Проверка SQL-инъекций

```bash
curl -X POST http://localhost:8080/api/v1.1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"username":"'"'"' OR 1=1 --","password":"x"}'
# → 401 Invalid credentials (инъекция не проходит)
```

### Проверка RBAC

```bash
# Логин как обычный user
curl -X POST http://localhost:8080/api/v1.1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"username":"user1","password":"user1"}'

# Попытка получить список пользователей — 403
curl http://localhost:8080/api/v1.1/auth/users \
  -H "Authorization: Bearer <USER_TOKEN>"
```


## Решение проблем

### `sqlite3.dll not found`

**Причина:** Windows не нашла SQLite.
**Решение:**
- Скачайте `sqlite3.dll` с https://www.sqlite.org/download.html
  (раздел **Precompiled Binaries for Windows**).
- Положите рядом с `rest_server.exe`.
- **Или** запустите на Windows 10/11 — подхватится встроенный
  `winsqlite3.dll` из `C:\Windows\System32`.

### `[ERROR] bind: Address already in use`

**Причина:** порт 8080 занят другим процессом.
**Решение:**

```powershell
Get-Process | Where-Object { $_.ProcessName -match "rest_server" }
Stop-Process -Name rest_server -Force
```

Или измените порт в `main.cpp`:

```cpp
svr.listen("0.0.0.0", 8081);
```

### 401 Unauthorized после логина

**Причины:**
1. Токен просрочен (по умолчанию 5 минут).
2. Сервер был перезапущен — таблица `sessions` очищается при старте.
3. В заголовке пропущен `Bearer `.

**Решение:** залогиньтесь заново, скопируйте свежий токен.

### 403 Forbidden на `/auth/users`

**Причина:** у текущего пользователя роль `user`, а не `admin`/`owner`.
**Решение:** залогиньтесь как `admin1` / `admin1`.


### Очистить базу

```powershell
# Остановите сервер, удалите файл, перезапустите
Remove-Item data\rest.db
.\rest_server.exe
```

При следующем запуске схема пересоздастся, стартовые пользователи
появятся снова.

## Вариант: рыночная активность акций

`POST /api/v1.1/works/calc-individual` принимает JSON-объект со следующими обязательными полями: `price`, `earnings_per_share`, `sales_per_share`, `book_value_per_share`, `trading_volume`, `average_trading_volume`, `industry_pe`, `industry_ps`, `industry_pb`.

Пример:

```json
{
  "price": 100,
  "earnings_per_share": 5,
  "sales_per_share": 40,
  "book_value_per_share": 50,
  "trading_volume": 500000,
  "average_trading_volume": 400000,
  "industry_pe": 18,
  "industry_ps": 3,
  "industry_pb": 2
}
```

Успешный расчёт возвращает `pe = 20`, `ps = 2.5`, `pb = 2`, статусы и сравнения с ориентирами. Неположительная прибыль или балансовая стоимость дают `null` для соответствующего мультипликатора. Нулевой ориентир отключает сравнение.

Расчёт требует Bearer-токен. Сначала выполните вход, затем передайте выданный токен:

```bash
curl -X POST http://localhost:8080/api/v1.1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"username":"user1","password":"user1"}'

curl -X POST http://localhost:8080/api/v1.1/works/calc-individual \
  -H "Content-Type: application/json" \
  -H "Authorization: Bearer <TOKEN>" \
  -d '{"price":100,"earnings_per_share":5,"sales_per_share":40,"book_value_per_share":50,"trading_volume":500000,"average_trading_volume":400000,"industry_pe":18,"industry_ps":3,"industry_pb":2}'
```

Сервер записывает успешный расчёт в общую таблицу `works`. В текущем учебном проекте `GET /api/v1.1/history` общедоступен и включает записи расчётов. Не используйте этот учебный сервис для закрытых входных данных.

## Лицензия

Учебный проект. Сторонние библиотеки:
- [`cpp-httplib`](https://github.com/yhirose/cpp-httplib) — MIT.
- [`SQLite`](https://sqlite.org) — Public Domain.
