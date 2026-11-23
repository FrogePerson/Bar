CREATE TABLE IF NOT EXISTS dishes (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    cost INTEGER NOT NULL,
    image_url VARCHAR(512) DEFAULT '/img/dish-placeholder.png',
    description TEXT DEFAULT '',
    recommended BOOLEAN DEFAULT FALSE,
    category VARCHAR(255) DEFAULT 'all'
);


INSERT INTO dishes (name, cost, image_url, description, category, recommended) VALUES ('Бургер0', 350, '/img/dish-placeholder.png', 'Описание 0', 'kitchen', 'TRUE');
INSERT INTO dishes (name, cost, image_url, description, category, recommended) VALUES ('Бургер1', 650, '/img/i.png', 'Описание 1', 'cocktails', 'TRUE');


CREATE TABLE IF NOT EXISTS events  (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    event_date TIMESTAMP,
    image_url VARCHAR(512) DEFAULT '/img/dish-placeholder.png',
    description TEXT DEFAULT '',
    recommended BOOLEAN DEFAULT FALSE
);


INSERT INTO events (name, event_date, image_url, description, recommended) VALUES ('Событие 0', '2023-10-10 18:00:00', '/img/dish-placeholder.png', 'Описание 0', TRUE);
INSERT INTO events (name, event_date, image_url, description, recommended) VALUES ('Событие 1', '2023-10-11 19:00:00', '/img/dish-placeholder.png', 'Описание 1', TRUE);


CREATE TABLE IF NOT EXISTS polls (
    id SERIAL PRIMARY KEY,
    question TEXT NOT NULL,
    place VARCHAR(255) DEFAULT 'main01',
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMP DEFAULT NOW()
);


CREATE TABLE IF NOT EXISTS poll_options (
    id SERIAL PRIMARY KEY,
    poll_id INTEGER NOT NULL REFERENCES polls(id) ON DELETE CASCADE,
    text VARCHAR(255) NOT NULL
);

CREATE TABLE IF NOT EXISTS poll_votes (
    id SERIAL PRIMARY KEY,
    poll_id INTEGER NOT NULL REFERENCES polls(id) ON DELETE CASCADE,
    option_id INTEGER NOT NULL REFERENCES poll_options(id) ON DELETE CASCADE,
    voter_id VARCHAR(64) NOT NULL,
    created_at TIMESTAMP DEFAULT NOW(),
    UNIQUE (poll_id, voter_id)
);

INSERT INTO polls (question, place, is_active) VALUES ('Что употребляем в эти выходные?', 'main01', TRUE);

INSERT INTO poll_options (poll_id, text) VALUES (1, 'Классический светлый лагер');
INSERT INTO poll_options (poll_id, text) VALUES (1, 'Хугарден вишневый');
INSERT INTO poll_options (poll_id, text) VALUES (1, 'Охота крепкая');
INSERT INTO poll_options (poll_id, text) VALUES (1, 'Балтика 9');
