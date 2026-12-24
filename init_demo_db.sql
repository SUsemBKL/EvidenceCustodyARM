PRAGMA foreign_keys = ON;

CREATE TABLE cases (
    case_id INTEGER PRIMARY KEY AUTOINCREMENT,
    case_number TEXT NOT NULL UNIQUE,
    article TEXT, investigator TEXT,
    opened_at TEXT NOT NULL DEFAULT (datetime('now')),
    status TEXT NOT NULL DEFAULT 'В производстве'
        CHECK (status IN ('В производстве','Закрыто','Приостановлено'))
);

CREATE TABLE evidence_types (
    type_id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL UNIQUE, category TEXT
);

CREATE TABLE personnel (
    person_id INTEGER PRIMARY KEY AUTOINCREMENT,
    full_name TEXT NOT NULL UNIQUE, position TEXT, unit TEXT, phone TEXT,
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0,1))
);

CREATE TABLE storage_locations (
    location_id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL UNIQUE, room TEXT,
    secure_level TEXT NOT NULL DEFAULT 'Стандарт'
        CHECK (secure_level IN ('Стандарт','Усиленный','Спецхранение'))
);

CREATE TABLE evidence_items (
    evidence_id INTEGER PRIMARY KEY AUTOINCREMENT,
    case_id INTEGER NOT NULL REFERENCES cases(case_id) ON DELETE RESTRICT,
    type_id INTEGER NOT NULL REFERENCES evidence_types(type_id) ON DELETE RESTRICT,
    storage_id INTEGER NOT NULL REFERENCES storage_locations(location_id) ON DELETE RESTRICT,
    current_holder_id INTEGER REFERENCES personnel(person_id) ON DELETE RESTRICT,
    registration_number TEXT NOT NULL UNIQUE,
    description TEXT NOT NULL,
    discovered_at TEXT NOT NULL DEFAULT (datetime('now')),
    discovered_by TEXT,
    quantity REAL NOT NULL DEFAULT 1 CHECK (quantity >= 0),
    unit TEXT NOT NULL DEFAULT 'шт.',
    seal_number TEXT,
    status TEXT NOT NULL DEFAULT 'Зарегистрировано'
        CHECK (status IN ('Зарегистрировано','На хранении','На экспертизе',
                          'Возвращено с экспертизы','Приобщено к делу',
                          'Уничтожено','Возвращено владельцу')),
    created_at TEXT NOT NULL DEFAULT (datetime('now')),
    updated_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE custody_transfers (
    transfer_id INTEGER PRIMARY KEY AUTOINCREMENT,
    evidence_id INTEGER NOT NULL REFERENCES evidence_items(evidence_id) ON DELETE CASCADE,
    from_person_id INTEGER REFERENCES personnel(person_id) ON DELETE SET NULL,
    to_person_id INTEGER NOT NULL REFERENCES personnel(person_id) ON DELETE RESTRICT,
    transferred_at TEXT NOT NULL DEFAULT (datetime('now')),
    reason TEXT, comment TEXT
);

CREATE TABLE audit_log (
    log_id INTEGER PRIMARY KEY AUTOINCREMENT,
    evidence_id INTEGER NOT NULL REFERENCES evidence_items(evidence_id) ON DELETE CASCADE,
    event_time TEXT NOT NULL DEFAULT (datetime('now')),
    action_type TEXT NOT NULL, old_value TEXT, new_value TEXT,
    performed_by TEXT, comment TEXT
);

CREATE TABLE users (
    user_id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL UNIQUE, password_hash TEXT,
    role TEXT NOT NULL DEFAULT 'registrar'
        CHECK (role IN ('registrar','expert','investigator','admin'))
);

CREATE VIEW v_evidence_summary AS
SELECT e.evidence_id, e.registration_number, e.discovered_at, c.case_number,
       t.name AS type_name, e.description, e.quantity, e.unit,
       s.name AS storage_name,
       COALESCE(p.full_name,'Не назначен') AS holder_name, e.status
FROM evidence_items e
JOIN cases c ON e.case_id=c.case_id
JOIN evidence_types t ON e.type_id=t.type_id
JOIN storage_locations s ON e.storage_id=s.location_id
LEFT JOIN personnel p ON e.current_holder_id=p.person_id;

CREATE INDEX idx_evidence_status ON evidence_items(status, discovered_at DESC);
CREATE INDEX idx_evidence_case   ON evidence_items(case_id);
CREATE INDEX idx_evidence_holder ON evidence_items(current_holder_id);
CREATE INDEX idx_transfer_ev     ON custody_transfers(evidence_id, transferred_at);

INSERT INTO cases (case_number, article, investigator, status) VALUES
 ('Д-2026/014','ст. 205 УК','Следователь Иванов И.И.','В производстве'),
 ('Д-2026/021','ст. 228 УК','Следователь Петров П.П.','В производстве'),
 ('Д-2026/033','ст. 158 УК','Следователь Сидоров С.С.','Закрыто');

INSERT INTO evidence_types (name, category) VALUES
 ('Огнестрельное оружие','Оружие'),('Наркотическое средство','Вещество'),
 ('Документ','Бумажный носитель'),('Электронное устройство','Техника'),
 ('Биологический образец','Биоматериал');

INSERT INTO personnel (full_name, position, unit) VALUES
 ('Регистраторова А.А.','Регистратор','Изолятор вещдоков'),
 ('Экспертов Б.Б.','Эксперт','СЭД'),
 ('Следователь В.В.','Следователь','СО'),
 ('Хранитель Г.Г.','Хранитель','ИВС');

INSERT INTO storage_locations (name, room, secure_level) VALUES
 ('Сейф №1','ИВС, к.12','Усиленный'),('Камера хранения','ИВС, к.15','Стандарт'),
 ('Спецсейф','СЭД, к.3','Спецхранение');

INSERT INTO evidence_items
 (case_id,type_id,storage_id,current_holder_id,registration_number,description,
  discovered_at,discovered_by,quantity,unit,seal_number,status) VALUES
 (1,1,1,1,'ВД-0001','Пистолет, без серии','2026-12-20 10:15:00','ОУР',1,'шт.','ПЛ-771','На хранении'),
 (1,3,2,1,'ВД-0002','Квитанция о переводе','2026-12-20 10:30:00','ОУР',1,'шт.','ПЛ-772','Зарегистрировано'),
 (2,2,3,2,'ВД-0003','Порошок белый','2026-12-21 14:00:00','ППС',12.5,'г','ПЛ-880','На экспертизе'),
 (2,4,2,1,'ВД-0004','Смартфон Samsung','2026-12-21 14:20:00','ППС',1,'шт.','ПЛ-881','На хранении'),
 (3,5,3,2,'ВД-0005','Смыв с рук','2026-12-22 09:00:00','Следователь',1,'проб.','ПЛ-990','Возвращено с экспертизы'),
 (1,3,2,3,'ВД-0006','Договор купли-продажи','2026-12-22 11:00:00','ОУР',1,'шт.','ПЛ-773','Приобщено к делу');

INSERT INTO custody_transfers (evidence_id,from_person_id,to_person_id,reason,comment) VALUES
 (1,1,1,'Приём на хранение','Опись составлена'),
 (3,1,2,'Направление на экспертизу','Постановление №12'),
 (5,2,1,'Возврат с экспертизы','Заключение №45');

INSERT INTO audit_log (evidence_id,action_type,old_value,new_value,performed_by,comment) VALUES
 (1,'Статус','Зарегистрировано','На хранении','Регистраторова А.А.','Первичная регистрация'),
 (3,'Статус','На хранении','На экспертизе','Регистраторова А.А.','Передан эксперту'),
 (5,'Статус','На экспертизе','Возвращено с экспертизы','Экспертов Б.Б.','Экспертиза завершена');