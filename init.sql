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


CREATE TABLE IF NOT EXISTS comment_boxes (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    place VARCHAR(255) DEFAULT 'main01',
    is_active BOOLEAN DEFAULT true,
    created_at TIMESTAMP DEFAULT NOW()
);

CREATE TABLE IF NOT EXISTS comments (
    id SERIAL PRIMARY KEY,
    box_id INTEGER NOT NULL REFERENCES comment_boxes(id) ON DELETE CASCADE,
    name VARCHAR(100) NOT NULL,
    txt TEXT NOT NULL,
    commentator_id VARCHAR(64) NOT NULL,
    created_at TIMESTAMP DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_comment_boxes_place_active ON comment_boxes (place, is_active);
CREATE INDEX IF NOT EXISTS idx_comments_box_id ON comments (box_id, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_comments_commentator_id ON comments (commentator_id, created_at DESC);

INSERT INTO comment_boxes (name, place, is_active)
VALUES ('Отзывы и впечатления', 'main01', true);

INSERT INTO comments (box_id, name, txt, commentator_id)
VALUES
    (1, 'Алексей', 'Отличные бургеры и уютная атмосфера, обязательно зайдем еще!', 'seed-user-1'),
    (1, 'Мария', 'Отличная жэба на главной странице!', 'seed-user-2');


CREATE TABLE IF NOT EXISTS dumps (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL UNIQUE,
    status BOOLEAN DEFAULT false,
    date INTEGER NOT NULL
);