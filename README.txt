СБОРКА И ЗАПУСК
1. Установить Qt 6 с компонентами Qt Widgets и Qt SQL, CMake и компилятор C++17.
2. Открыть Qt Creator -> File -> Open File or Project -> выбрать CMakeLists.txt.
3. Выбрать комплект Desktop Qt 6 и выполнить Configure.
4. Создать файл evidence.db и выполнить в нём весь init_demo_db.sql через DB Browser for SQLite / SQLiteStudio.
5. Положить evidence.db в рабочую папку запуска приложения (рядом с исполняемым файлом) и нажать Run.
КАК СВЯЗАНЫ C++ И SQLITE
Qt SQL включает драйвер QSQLITE. DatabaseManager::open() открывает файл базы и включает PRAGMA foreign_keys=ON.
Передача вещдока (transferEvidence) объединяет UPDATE evidence_items, INSERT custody_transfers и INSERT audit_log
одной транзакцией; при ошибке — rollback(). QSqlQueryModel выводит представление v_evidence_summary в QTableView.
ОГРАНИЧЕНИЯ УЧЕБНОЙ ВЕРСИИ
Интерфейс показывает реестр, ищет вещдоки, выполняет передачу с журналированием, показывает историю цепочки
сохранности и экспортирует CSV. Формы ведения справочников и полноценная авторизация оставлены для расширения.