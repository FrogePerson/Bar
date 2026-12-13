CREATE TABLE IF NOT EXISTS dishes (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    cost INTEGER NOT NULL,
    image_url VARCHAR(512) DEFAULT '/img/dish-placeholder.png',
    description TEXT DEFAULT '',
    recommended BOOLEAN DEFAULT FALSE,
    category VARCHAR(255) DEFAULT 'kitchen',
    likes INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS img_name(
    id SERIAL PRIMARY KEY,
    num INTEGER NOT null DEFAULT 1
);

INSERT INTO img_name DEFAULT VALUES;

INSERT INTO dishes (name, cost, image_url, description, category, recommended, likes) VALUES ('Бургер0', 350, '/img/dish-placeholder.png', 'Описание 0', 'kitchen', 'TRUE', 0);
INSERT INTO dishes (name, cost, image_url, description, category, recommended, likes) VALUES ('Бургер1', 650, '/img/i.png', 'Описание 1', 'drinks', 'FALSE', 0);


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

CREATE TABLE IF NOT EXISTS gallery_sections (
    id SERIAL PRIMARY KEY,
    slug VARCHAR(64) NOT NULL UNIQUE,      -- overview, hall_1, hall_2, kitchen_burgers, kitchen_beer
    block_type VARCHAR(32) NOT NULL,       -- overview | hall | kitchen
    subtitle VARCHAR(255) DEFAULT '',      -- Надзаголовок (например: "ЗАЛ №1 • ДО 45 ГОСТЕЙ")
    title VARCHAR(255) NOT NULL,           -- Заголовок раздела
    lead_text TEXT DEFAULT '',             -- Первый акцентный абзац
    body_text TEXT DEFAULT '',             -- Основное описание
    highlight_text VARCHAR(255) DEFAULT '',-- Выделенная строка-фишка внизу текста
    video_url VARCHAR(512) DEFAULT '',     -- Видео (заполнено у overview)
    sort_order INTEGER DEFAULT 0
);

CREATE TABLE IF NOT EXISTS gallery_images (
    id SERIAL PRIMARY KEY,
    section_id INTEGER NOT NULL REFERENCES gallery_sections(id) ON DELETE CASCADE,
    image_url VARCHAR(512) NOT NULL DEFAULT '/img/dish-placeholder.png',
    caption VARCHAR(255) DEFAULT '',
    sort_order INTEGER DEFAULT 0
);

CREATE INDEX IF NOT EXISTS idx_gallery_sections_order ON gallery_sections (sort_order, id);
CREATE INDEX IF NOT EXISTS idx_gallery_images_section ON gallery_images (section_id, sort_order, id);

-- Начальное заполнение
INSERT INTO gallery_sections (slug, block_type, subtitle, title, lead_text, body_text, highlight_text, video_url, sort_order)
VALUES
(
    'overview',
    'overview',
    'АТМОСФЕРА БАРА 12.8',
    'Два зала, честная кухня и правильный хмель',
    'Пространство на Ленинградском шоссе, где вечер начинается с холодного бокала и заканчивается под живой звук.',
    'Мы объединили камерность классического паба и комфорт современного лофта. Два разных по настроению зала позволяют выбрать формат под любой вечер — от шумной встречи с друзьями у барной стойки до спокойного ужина компанией.',
    'Ежедневно с 16:00 до 03:00 • Два зала • Открытая барная стойка',
    'https://commondatastorage.googleapis.com/gtv-videos-bucket/sample/ForBiggerBlazes.mp4',
    1
),
(
    'hall_1',
    'hall',
    'ЗАЛ №1 • ОСНОВНОЙ ЗАЛ',
    'Барный зал',
    'Сердце заведения с длинной контактной стойкой, приглушённым тёплым светом и живой атмосферой.',
    'Здесь удобно следить за работой барменов, пробовать новинки с кранов и собираться на вечерние трансляции и концерты. Массивное дерево, кирпичная кладка и комфортная посадка для пар и больших компаний.',
    'До 45 гостей • Контактная стойка • Сцена для живой музыки',
    '',
    2
),
(
    'hall_2',
    'hall',
    'ЗАЛ №2 • КАМЕРНЫЙ ЗАЛ',
    'Лаунж-зал',
    'Более спокойное и приватное пространство для душевных разговоров, ужинов и праздников.',
    'Мягкие диваны, зонированное освещение и отдельный музыкальный фон. Идеальный вариант, если хочется отдохнуть своей компанией, отметить день рождения или провести неформальную встречу без лишней суеты.',
    'До 25 гостей • Мягкие зоны • Возможна бронь под закрытые мероприятия',
    '',
    3
),
(
    'kitchen_burgers',
    'kitchen',
    'КУХНЯ • ФИРМЕННЫЕ БУРГЕРЫ',
    'Сочные бургеры на огне',
    'Мраморная говядина, свежие бриоши и авторские соусы собственного приготовления.',
    'Мы готовим котлеты нужной прожарки на гриле, не экономим на сыре и подбираем сочетания так, чтобы каждый бургер идеально раскрывался в паре с крафтовым пивом или коктейлем.',
    '100% говядина • Свежая выпечка • Подача с хрустящим картофелем',
    '',
    4
),
(
    'kitchen_beer',
    'kitchen',
    'БАР • КРАНЫ И БУТЫЛКИ',
    'Крафтовое и классическое пиво',
    'От хрустящего немецкого лагера и плотного стаута до ароматных IPA от лучших пивоварен.',
    'Линейка на кранах регулярно обновляется, а бармены всегда помогут подобрать сорт под настроение и блюдо — будь то классический бургер, острые закуски или фирменный плов.',
    'Более 15 сортов на кранах • Охлаждённые бокалы • Дегустационные сеты',
    '',
    5
);

INSERT INTO gallery_images (section_id, image_url, caption, sort_order)
SELECT id, '/img/dish-placeholder.png', 'Бар 12.8 — общий вид', 1 FROM gallery_sections WHERE slug = 'overview';

INSERT INTO gallery_images (section_id, image_url, caption, sort_order)
SELECT id, '/img/dish-placeholder.png', 'Основной зал — барная стойка', 1 FROM gallery_sections WHERE slug = 'hall_1'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Основной зал — вечерний свет', 2 FROM gallery_sections WHERE slug = 'hall_1'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Основной зал — посадочные зоны', 3 FROM gallery_sections WHERE slug = 'hall_1';

INSERT INTO gallery_images (section_id, image_url, caption, sort_order)
SELECT id, '/img/dish-placeholder.png', 'Лаунж-зал — мягкие диваны', 1 FROM gallery_sections WHERE slug = 'hall_2'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Лаунж-зал — зона для компаний', 2 FROM gallery_sections WHERE slug = 'hall_2'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Лаунж-зал — детали интерьера', 3 FROM gallery_sections WHERE slug = 'hall_2';

INSERT INTO gallery_images (section_id, image_url, caption, sort_order)
SELECT id, '/img/dish-placeholder.png', 'Фирменный бургер 12.8', 1 FROM gallery_sections WHERE slug = 'kitchen_burgers'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Подача с картофелем и соусами', 2 FROM gallery_sections WHERE slug = 'kitchen_burgers'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Открытый гриль на кухне', 3 FROM gallery_sections WHERE slug = 'kitchen_burgers';

INSERT INTO gallery_images (section_id, image_url, caption, sort_order)
SELECT id, '/img/dish-placeholder.png', 'Линейка кранов бара', 1 FROM gallery_sections WHERE slug = 'kitchen_beer'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Крафтовые новинки недели', 2 FROM gallery_sections WHERE slug = 'kitchen_beer'
UNION ALL
SELECT id, '/img/dish-placeholder.png', 'Дегустационный сет', 3 FROM gallery_sections WHERE slug = 'kitchen_beer';



CREATE TABLE IF NOT EXISTS bookings (
    id SERIAL PRIMARY KEY,
    user_id VARCHAR(64) NOT NULL,
    user_number BIGINT NOT NULL,
    start_time TIMESTAMP NOT NULL,
    sum_users INTEGER NOT NULL,
    description TEXT DEFAULT '',
    status INTEGER NOT NULL DEFAULT 0,
    created_at TIMESTAMP DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_bookings_user_id ON bookings (user_id, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_bookings_user_number ON bookings (user_number, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_bookings_start_time ON bookings (start_time DESC);


CREATE TABLE IF NOT EXISTS main_photo (
    id SERIAL PRIMARY KEY,
    image_url VARCHAR(512) NOT NULL DEFAULT '/img/i.png',
    updated_at TIMESTAMP DEFAULT NOW()
);

INSERT INTO main_photo (id, image_url)
VALUES (1, '/img/i.png')
ON CONFLICT (id) DO NOTHING;

CREATE TABLE IF NOT EXISTS site_logo (
    id SERIAL PRIMARY KEY,
    image_url VARCHAR(512) NOT NULL DEFAULT '/img/vaz10.jpeg',
    updated_at TIMESTAMP DEFAULT NOW()
);

INSERT INTO site_logo (id, image_url)
VALUES (1, '/img/vaz10.jpeg')
ON CONFLICT (id) DO NOTHING;