document.addEventListener('DOMContentLoaded', () => {
    // Ограничение даты для бронирования (из твоего оригинального кода)
    const dateInput = document.getElementById('bookingDate');
    if (dateInput) {
        dateInput.min = new Date().toISOString().split('T')[0];
    }

    fetchEvents();
    fetchGallery();
    fetchMainPhoto();
    fetchLogo();
    
    // Загружаем категорию 'all' по умолчанию
    fetchMenu('top'); 
});

// Экранирование HTML
function escapeHtml(str) {
    if (!str) return '';
    return String(str)
        .replace(/&/g, '&amp;')
        .replace(/</g, '&lt;')
        .replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;')
        .replace(/'/g, '&#039;');
}

// ---------------------------------------------------
// ЛОГИКА МЕНЮ
// ---------------------------------------------------
const LIKED_STORAGE_KEY = 'bar_liked_dishes';

const EMPTY_HEART_SVG = `
    <svg width="19" height="19" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
        <path d="M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"></path>
    </svg>`;

function getLikedDishIds() {
    try {
        const raw = localStorage.getItem(LIKED_STORAGE_KEY);
        const parsed = raw ? JSON.parse(raw) : [];
        return new Set(Array.isArray(parsed) ? parsed.map(Number) : []);
    } catch (_) {
        return new Set();
    }
}

function saveLikedDishIds(idSet) {
    try {
        localStorage.setItem(LIKED_STORAGE_KEY, JSON.stringify([...idSet]));
    } catch (_) { }
}

async function fetchMenu(category = 'top') {
    const regularContainer = document.getElementById('menu-regular-container') || document.getElementById('menu-container');
    const topContainer = document.getElementById('menu-top-container');

    try {
        const response = await fetch(`/api/menu?category=${encodeURIComponent(category)}`);
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);

        const dishes = await response.json();
        renderMenu(dishes);
    } catch (err) {
        console.warn('Сервер /api/menu недоступен:', err);
        regularContainer.innerHTML = '<p class="loading">Меню обновляется. Уточняйте позиции у бармена.</p>';
        if (topContainer) topContainer.innerHTML = '';
    }
}

function renderMenu(dishes) {
    const regularContainer = document.getElementById('menu-regular-container') || document.getElementById('menu-container');
    const topContainer = document.getElementById('menu-top-container');

    if (!dishes || dishes.length === 0) {
        regularContainer.innerHTML = '<p class="loading">В данной категории пока ничего нет.</p>';
        if (topContainer) topContainer.innerHTML = '';
        return;
    }

    const likedIds = getLikedDishIds();

    const createCard = (dish) => {
        const imageUrl = (dish.imageUrl || dish.image_url) ? escapeHtml(dish.imageUrl || dish.image_url) : 'img/dish-placeholder.png';
        const name = dish.name ? escapeHtml(dish.name) : 'Без названия';
        const cost = Number(dish.cost) || 0;
        const description = dish.description ? escapeHtml(dish.description) : '';
        const isLiked = likedIds.has(Number(dish.id));

        return `
            <div class="menu-card" onclick="openDishLightbox(this)">
                <button type="button"
                        class="like-btn ${isLiked ? 'liked' : ''}"
                        aria-label="Нравится"
                        onclick="toggleDishLike(event, ${Number(dish.id)}, this)">
                    ${isLiked ? '❤️' : EMPTY_HEART_SVG}
                </button>
                <img class="menu-img"
                     src="${imageUrl}"
                     alt="${name}"
                     loading="lazy"
                     onerror="this.onerror=null; this.style.visibility='hidden';">
                <div class="menu-info">
                    <div class="menu-header-row">
                        <span class="dish-name">${name}</span>
                        <span class="dish-cost">${cost} ₽</span>
                    </div>
                    ${description ? `<p class="dish-desc">${description}</p>` : ''}
                </div>
            </div>
        `;
    };

    if (regularContainer) {
        regularContainer.innerHTML = dishes.map(createCard).join('');
    }
}

async function toggleDishLike(event, dishId, btnEl) {
    event.stopPropagation(); // Не открываем лайтбокс при клике на сердечко

    if (btnEl.disabled) return;
    btnEl.disabled = true;

    const likedIds = getLikedDishIds();
    const willLike = !likedIds.has(dishId);
    const delta = willLike ? 1 : -1;

    // Мгновенно переключаем вид кнопки
    btnEl.classList.toggle('liked', willLike);
    btnEl.innerHTML = willLike ? '❤️' : EMPTY_HEART_SVG;

    if (willLike) likedIds.add(dishId);
    else likedIds.delete(dishId);
    saveLikedDishIds(likedIds);

    try {
        const response = await fetch('/api/menu/like', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ id: dishId, delta })
        });
        if (!response.ok) throw new Error(`HTTP ${response.status}`);
    } catch (err) {
        console.warn('Не удалось отправить лайк:', err);
        // Откатываем визуал при ошибке сети
        btnEl.classList.toggle('liked', !willLike);
        btnEl.innerHTML = !willLike ? '❤️' : EMPTY_HEART_SVG;
        if (willLike) likedIds.delete(dishId);
        else likedIds.add(dishId);
        saveLikedDishIds(likedIds);
    } finally {
        btnEl.disabled = false;
    }
}

function filterMenu(category, event) {
    document.querySelectorAll('.tab-btn').forEach(btn => btn.classList.remove('active'));
    if (event && event.target) {
        event.target.classList.add('active');
    }
    fetchMenu(category);
}

// ---------------------------------------------------
// АФИША 
// ---------------------------------------------------
async function fetchEvents() {
    const container = document.getElementById('events-container');
    if (!container) return;

    try {
        const response = await fetch('/api/events');
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);
        const events = await response.json();

        if (!Array.isArray(events) || events.length === 0) {
            container.innerHTML = '<p class="loading">На ближайшие дни мероприятий не запланировано.</p>';
            return;
        }

        // Рендерим большие слайды-баннеры
        container.innerHTML = events.map(evt => `
            <a href="/event.html?id=${evt.id}" class="event-banner-slide">
                <img class="event-banner-img" 
                     src="${escapeHtml(evt.imageUrl || evt.image_url) || ''}" 
                     alt="${escapeHtml(evt.name)}" 
                     loading="lazy"
                     onerror="this.style.display='none'">
                <div class="event-banner-overlay"></div>
                <div class="event-banner-content">
                    <span class="event-banner-date">${escapeHtml(evt.event_date || evt.formatted_date)}</span>
                    <h3 class="event-banner-title">${escapeHtml(evt.name)}</h3>
                    <p class="event-banner-desc">${escapeHtml(evt.description)}</p>
                </div>
            </a>
        `).join('');
    } catch (err) {
        console.warn('Сервер /api/events недоступен:', err);
        container.innerHTML = '<p class="loading">Афиша событий временно недоступна.</p>';
    }
}


// ---------------------------------------------------
// ЛОГИКА СТРЕЛОК И АВТОПРОКРУТКИ ДЛЯ АФИШИ
// ---------------------------------------------------
document.addEventListener('DOMContentLoaded', () => {
    const container = document.getElementById('events-container');
    const prevBtn = document.getElementById('events-prev');
    const nextBtn = document.getElementById('events-next');

    if (!container) return;

    const AUTOPLAY_DELAY = 4000;
    let autoplayTimer = null;

    function getScrollStep() {
        const firstCard = container.querySelector('.event-banner-slide');
        if (!firstCard) return container.clientWidth * 0.85;
        const gap = parseFloat(getComputedStyle(container).gap) || 20;
        return firstCard.offsetWidth + gap;
    }

    function scrollNext() {
        if (container.scrollWidth <= container.clientWidth + 5) return;

        const isAtEnd = container.scrollLeft + container.clientWidth >= container.scrollWidth - 10;
        if (isAtEnd) {
            container.scrollTo({ left: 0, behavior: 'smooth' });
        } else {
            container.scrollBy({ left: getScrollStep(), behavior: 'smooth' });
        }
    }

    function scrollPrev() {
        if (container.scrollWidth <= container.clientWidth + 5) return;

        if (container.scrollLeft <= 10) {
            container.scrollTo({ left: container.scrollWidth, behavior: 'smooth' });
        } else {
            container.scrollBy({ left: -getScrollStep(), behavior: 'smooth' });
        }
    }

    function startAutoplay() {
        stopAutoplay();
        autoplayTimer = setInterval(scrollNext, AUTOPLAY_DELAY);
    }

    function stopAutoplay() {
        if (autoplayTimer) {
            clearInterval(autoplayTimer);
            autoplayTimer = null;
        }
    }

    if (prevBtn) {
        prevBtn.addEventListener('click', () => {
            scrollPrev();
            startAutoplay();
        });
    }

    if (nextBtn) {
        nextBtn.addEventListener('click', () => {
            scrollNext();
            startAutoplay();
        });
    }

    const wrapper = container.closest('.events-slider-wrapper') || container;
    wrapper.addEventListener('mouseenter', stopAutoplay);
    wrapper.addEventListener('mouseleave', startAutoplay);
    container.addEventListener('touchstart', stopAutoplay, { passive: true });
    container.addEventListener('touchend', startAutoplay, { passive: true });

    document.addEventListener('visibilitychange', () => {
        if (document.hidden) stopAutoplay();
        else startAutoplay();
    });

    startAutoplay();
});



// ---------------------------------------------------
// ГАЛЕРЕЯ 
// ---------------------------------------------------
async function fetchGallery() {
    const container = document.getElementById('gallery-container');
    try {
        const response = await fetch('/api/gallery');
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);
        const photos = await response.json();

        if (!photos || photos.length === 0) {
            container.innerHTML = '<p class="loading">Фотографии обновляются.</p>';
            return;
        }

        container.innerHTML = photos.map(photo => `
            <div class="gallery-item">
                <img src="${escapeHtml(photo.imageUrl)}" 
                     alt="${escapeHtml(photo.caption || 'Интерьер бара')}" 
                     loading="lazy">
            </div>
        `).join('');
    } catch (err) {
        console.warn('Сервер /api/gallery недоступен:', err);
        container.innerHTML = '<p class="loading">Галерея временно недоступна.</p>';
    }
}

// ---------------------------------------------------
// БРОНИРОВАНИЕ
// ---------------------------------------------------
const BOOKING_STATUS_META = {
    0: { text: 'Ожидает подтверждения', cls: 'status-created', active: true },
    1: { text: 'Подтверждено', cls: 'status-confirmed', active: true },
    2: { text: 'Отменено вами', cls: 'status-canceled', active: false },
    3: { text: 'Отменено администратором', cls: 'status-canceled', active: false }
};

function setBookingMessage(text = '', color = '#fff') {
    const el = document.getElementById('bookingStatusMsg');
    if (!el) return;
    el.style.color = color;
    el.textContent = text;
}

function formatBookingPhone(num) {
    const s = String(num || '');
    if (s.length === 11 && s.startsWith('7')) {
        return `+7 (${s.slice(1, 4)}) ${s.slice(4, 7)}-${s.slice(7, 9)}-${s.slice(9, 11)}`;
    }
    return s ? `+${s}` : '—';
}

function formatBookingStartTime(str) {
    // "2026-12-02 19:30" -> "02.12.2026 в 19:30"
    if (!str || str.length < 16) return str || '—';
    const [datePart, timePart] = str.split(' ');
    const [y, m, d] = datePart.split('-');
    return `${d}.${m}.${y} в ${timePart}`;
}

function showBookingForm() {
    const view = document.getElementById('myBookingView');
    const form = document.getElementById('bookingForm');
    if (view) view.style.display = 'none';
    if (form) form.style.display = '';
}

function renderMyBooking(booking) {
    const view = document.getElementById('myBookingView');
    const form = document.getElementById('bookingForm');
    if (!view || !form) return;

    const meta = BOOKING_STATUS_META[booking.status] || BOOKING_STATUS_META[0];

    const actionHtml = meta.active
        ? `<button type="button" class="btn-danger-outline" id="cancelBookingBtn" onclick="cancelMyBooking()">Отменить бронирование</button>`
        : `<button type="button" class="btn btn-primary btn-block" onclick="showBookingForm()">Забронировать новый столик</button>`;

    view.innerHTML = `
        <span class="booking-badge ${meta.cls}">${meta.text}</span>
        <div class="booking-card">
            <div class="booking-card-row">
                <span class="booking-card-label">Дата и время</span>
                <span class="booking-card-value">${escapeHtml(formatBookingStartTime(booking.startTime))}</span>
            </div>
            <div class="booking-card-row">
                <span class="booking-card-label">Гостей</span>
                <span class="booking-card-value">${Number(booking.sumUsers) || 0}</span>
            </div>
            <div class="booking-card-row">
                <span class="booking-card-label">Телефон</span>
                <span class="booking-card-value">${escapeHtml(formatBookingPhone(booking.userNumber))}</span>
            </div>
            ${booking.description ? `
            <div class="booking-card-row">
                <span class="booking-card-label">Комментарий</span>
                <span class="booking-card-value">${escapeHtml(booking.description)}</span>
            </div>` : ''}
        </div>
        ${actionHtml}
    `;

    form.style.display = 'none';
    view.style.display = 'flex';
}

async function loadMyBooking() {
    setBookingMessage('Проверка бронирования...', '#aaa');

    try {
        const response = await fetch('/api/booking');
        if (response.status === 404) {
            setBookingMessage('');
            showBookingForm();
            return;
        }
        if (!response.ok) throw new Error(`HTTP ${response.status}`);

        const booking = await response.json();
        setBookingMessage('');
        renderMyBooking(booking);
    } catch (err) {
        console.warn('Не удалось проверить бронь:', err);
        setBookingMessage('');
        showBookingForm();
    }
}

function openBookingModal() {
    const modal = document.getElementById('bookingModal');
    const dateInput = document.getElementById('bookingDate');
    if (dateInput && !dateInput.min) {
        dateInput.min = new Date().toISOString().split('T')[0];
    }

    modal.style.display = 'flex';
    modal.setAttribute('aria-hidden', 'false');
    loadMyBooking();
}

function closeBookingModal() {
    const modal = document.getElementById('bookingModal');
    modal.style.display = 'none';
    modal.setAttribute('aria-hidden', 'true');
    setBookingMessage('');
}

window.addEventListener('click', (event) => {
    const modal = document.getElementById('bookingModal');
    if (event.target === modal) closeBookingModal();
});

async function submitBooking(event) {
    event.preventDefault();
    const btn = document.getElementById('bookingSubmitBtn');
    btn.disabled = true;
    btn.innerText = 'Отправка...';
    setBookingMessage('');

    const formData = new FormData(event.target);
    const payload = Object.fromEntries(formData.entries());
    payload.persons = Number(payload.persons);

    try {
        const response = await fetch('/api/booking', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(payload)
        });

        if (response.ok) {
            const booking = await response.json();
            event.target.reset();
            renderMyBooking(booking);
            setBookingMessage('Заявка принята! Мы свяжемся с вами для подтверждения.', '#4caf50');
        } else {
            const errText = await response.text();
            setBookingMessage(errText || 'Не удалось оформить бронь. Позвоните нам напрямую.', '#f44336');
        }
    } catch (e) {
        console.error(e);
        setBookingMessage('Сервер временно недоступен. Позвоните по телефону бара.', '#f44336');
    } finally {
        btn.disabled = false;
        btn.innerText = 'Подтвердить заявку';
    }
}

async function cancelMyBooking() {
    if (!confirm('Вы уверены, что хотите отменить бронирование?')) return;

    const btn = document.getElementById('cancelBookingBtn');
    if (btn) {
        btn.disabled = true;
        btn.textContent = 'Отмена...';
    }
    setBookingMessage('');

    try {
        const response = await fetch('/api/booking', { method: 'DELETE' });
        if (response.ok) {
            const updated = await response.json();
            renderMyBooking(updated);
            setBookingMessage('Бронирование отменено.', '#c8a97e');
        } else {
            const errText = await response.text();
            setBookingMessage(errText || 'Не удалось отменить бронирование.', '#f44336');
            if (btn) {
                btn.disabled = false;
                btn.textContent = 'Отменить бронирование';
            }
        }
    } catch (e) {
        console.error(e);
        setBookingMessage('Ошибка сети при отмене бронирования.', '#f44336');
        if (btn) {
            btn.disabled = false;
            btn.textContent = 'Отменить бронирование';
        }
    }
}


// Загружает опрос для конкретного контейнера по его data-place
async function fetchPolls(container) {
    const place = container.dataset.place || 'main01';

    // Удаляем ранее дорисованные дополнительные карточки при повторном вызове
    let next = container.nextElementSibling;
    while (next && next.classList.contains('poll-widget-extra') && next.dataset.place === place) {
        const toRemove = next;
        next = next.nextElementSibling;
        toRemove.remove();
    }

    try {
        const response = await fetch(`/api/polls?place=${encodeURIComponent(place)}`);
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);

        const polls = await response.json();
        if (!Array.isArray(polls) || polls.length === 0) {
            container.style.display = 'none';
            container.innerHTML = '';
            return;
        }

        // Первый опрос рендерим в исходный контейнер
        container.style.display = '';
        renderPoll(container, polls[0]);

        // Остальные опросы вставляем отдельными карточками .poll-widget сразу после него
        let anchor = container;
        for (let i = 1; i < polls.length; i++) {
            const extra = document.createElement('div');
            extra.className = 'poll-widget poll-widget-extra';
            extra.dataset.place = place;
            renderPoll(extra, polls[i]);
            anchor.insertAdjacentElement('afterend', extra);
            anchor = extra;
        }
    } catch (err) {
        console.warn(`Не удалось загрузить опросы (${place}):`, err);
        container.style.display = 'none';
    }
}

// Отрисовка карточки опроса
function renderPoll(container, poll) {
    const hasVoted = poll.options.some(opt => opt.votedByMe);
    const total = Number(poll.totalVotes) || 0;

    const optionsHtml = poll.options.map(opt => {
        const percent = total > 0 ? Math.round((opt.votes / total) * 100) : 0;
        const text = escapeHtml(opt.text);
        const mark = opt.votedByMe ? '✓ ' : '';

        return `
            <button type="button"
                    class="poll-option ${opt.votedByMe ? 'voted' : ''}"
                    onclick="voteInPoll(${opt.id}, this)">
                <div class="poll-bar" style="width: ${hasVoted ? percent : 0}%"></div>
                <span class="poll-text">${mark}${text}</span>
                ${hasVoted ? `<span class="poll-percent">${percent}%</span>` : ''}
            </button>
        `;
    }).join('');

    container.innerHTML = `
        <h3 class="poll-question">${escapeHtml(poll.question)}</h3>
        <div class="poll-options">${optionsHtml}</div>
        <div class="poll-footer">Всего голосов: ${total}</div>
    `;
}

// Отправка голоса на /api/poll/vote
async function voteInPoll(optionId, buttonEl) {
    const container = buttonEl.closest('.poll-widget');
    if (!container) return;

    const place = container.dataset.place || 'main01';
    container.querySelectorAll('.poll-option').forEach(btn => btn.disabled = true);

    try {
        const response = await fetch('/api/poll/vote', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ optionId, place })
        });

        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);

        const updatedPoll = await response.json();
        if (updatedPoll && updatedPoll.options) {
            renderPoll(container, updatedPoll);
        }
    } catch (err) {
        console.error('Ошибка при голосовании:', err);
        container.querySelectorAll('.poll-option').forEach(btn => btn.disabled = false);
    }
}
// Автоматически инициализируем все блоки .poll-widget на странице
document.addEventListener('DOMContentLoaded', () => {
    document.querySelectorAll('.poll-widget:not(.poll-widget-extra)').forEach(fetchPolls);
});

async function fetchCommentBox(container) {
    const place = container.dataset.place || 'main01';

    try {
        const response = await fetch(`/api/comments?place=${encodeURIComponent(place)}`);
        if (response.status === 404) {
            container.style.display = 'none';
            return;
        }
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);

        const box = await response.json();
        if (!box || !box.id) {
            container.style.display = 'none';
            return;
        }
        container.style.display = '';
        renderCommentBox(container, box);
    } catch (err) {
        console.warn(`Не удалось загрузить комментарии (${place}):`, err);
        container.style.display = 'none';
    }
}

function renderCommentBox(container, box) {
    container.dataset.boxId = box.id;

    // Если разметка формы еще не создана — создаем каркас
    if (!container.querySelector('.comment-form')) {
        container.innerHTML = `
            <h3 class="comment-title"></h3>
            <form class="comment-form">
                <input type="text" name="name" maxlength="100" required placeholder="Ваше имя">
                <textarea name="txt" rows="3" maxlength="1000" required placeholder="Ваш комментарий..."></textarea>
                <button type="submit">Отправить</button>
                <div class="comment-status"></div>
            </form>
            <div class="comment-list"></div>
        `;

        container.querySelector('.comment-form').addEventListener('submit', (e) => {
            e.preventDefault();
            submitComment(container, e.target);
        });
    }

    container.querySelector('.comment-title').textContent = box.name || 'Комментарии';

    // Автоподстановка имени, если пользователь уже оставлял комментарий с этой кукой
    const nameInput = container.querySelector('input[name="name"]');
    if (box.savedName && !nameInput.value.trim()) {
        nameInput.value = box.savedName;
    }

    const listEl = container.querySelector('.comment-list');
    const comments = Array.isArray(box.comments) ? box.comments : [];

    if (comments.length === 0) {
        listEl.innerHTML = '<p class="comment-empty">Пока нет комментариев. Будьте первым!</p>';
        return;
    }

    listEl.innerHTML = comments.map(cmt => `
        <div class="comment-item">
            <div class="comment-author">${escapeHtml(cmt.name)}</div>
            <p class="comment-text">${escapeHtml(cmt.txt)}</p>
        </div>
    `).join('');
}

async function submitComment(container, form) {
    const boxId = Number(container.dataset.boxId);
    const place = container.dataset.place || 'main01';
    const statusEl = form.querySelector('.comment-status');
    const submitBtn = form.querySelector('button[type="submit"]');

    const name = form.name.value.trim();
    const txt = form.txt.value.trim();

    if (!name || !txt) return;

    submitBtn.disabled = true;
    statusEl.style.color = '#aaa';
    statusEl.textContent = 'Отправка...';

    try {
        const response = await fetch('/api/comment', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ boxId, place, name, txt })
        });

        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);

        const updatedBox = await response.json();
        form.txt.value = '';
        statusEl.style.color = '#4caf50';
        statusEl.textContent = 'Комментарий добавлен!';

        if (updatedBox && updatedBox.comments) {
            renderCommentBox(container, updatedBox);
        } else {
            fetchCommentBox(container);
        }
    } catch (err) {
        console.error('Ошибка при отправке комментария:', err);
        statusEl.style.color = '#f44336';
        statusEl.textContent = 'Не удалось отправить комментарий.';
    } finally {
        submitBtn.disabled = false;
    }
}

document.addEventListener('DOMContentLoaded', () => {
    document.querySelectorAll('.comment-widget').forEach(fetchCommentBox);
});

async function fetchGallery() {
    const container = document.getElementById('gallery-container');
    if (!container) return;

    try {
        const response = await fetch('/api/gallery');
        if (!response.ok) throw new Error(`HTTP error: ${response.status}`);

        const sections = await response.json();
        renderGallery(sections);
    } catch (err) {
        console.warn('Сервер /api/gallery недоступен:', err);
        container.innerHTML = '<p class="loading">Галерея временно недоступна.</p>';
    }
}

function buildPhotoGalleryHtml(section) {
    const images = Array.isArray(section.images) && section.images.length > 0
        ? section.images
        : [{ imageUrl: '/img/dish-placeholder.png', caption: section.title || '' }];

    const mainImg = images[0];
    const mainUrl = escapeHtml(mainImg.imageUrl || '/img/dish-placeholder.png');
    const mainCaption = escapeHtml(mainImg.caption || '');

    const thumbsHtml = images.length > 1
        ? `<div class="showcase-thumbs">
            ${images.map((img, idx) => {
            const url = escapeHtml(img.imageUrl || '/img/dish-placeholder.png');
            const cap = escapeHtml(img.caption || '');
            return `
                    <button type="button"
                            class="showcase-thumb ${idx === 0 ? 'active' : ''}"
                            data-src="${url}"
                            data-caption="${cap}"
                            onclick="selectGalleryThumb(this)">
                        <img src="${url}" alt="${cap}" loading="lazy">
                    </button>
                `;
        }).join('')}
           </div>`
        : '';

    return `
        <div class="showcase-media">
            <div class="showcase-main-photo-wrap" onclick="openGalleryLightboxFromCard(this)">
                <img class="showcase-main-photo" src="${mainUrl}" alt="${mainCaption}" loading="lazy">
                <div class="showcase-photo-caption" ${mainCaption ? '' : 'style="display:none;"'}>${mainCaption}</div>
            </div>
            ${thumbsHtml}
        </div>
    `;
}

function buildTextFieldsHtml(section) {
    const subtitle = section.subtitle ? `<span class="showcase-subtitle">${escapeHtml(section.subtitle)}</span>` : '';
    const title = section.title ? `<h3 class="showcase-title">${escapeHtml(section.title)}</h3>` : '';
    const lead = section.leadText ? `<p class="showcase-lead">${escapeHtml(section.leadText)}</p>` : '';
    const body = section.bodyText ? `<p class="showcase-body">${escapeHtml(section.bodyText)}</p>` : '';
    const highlight = section.highlightText ? `<div class="showcase-highlight">${escapeHtml(section.highlightText)}</div>` : '';

    return `
        <div class="showcase-text">
            ${subtitle}
            ${title}
            ${lead}
            ${body}
            ${highlight}
        </div>
    `;
}

function renderGallery(sections) {
    const container = document.getElementById('gallery-container');
    if (!container) return;

    if (!Array.isArray(sections) || sections.length === 0) {
        container.innerHTML = '<p class="loading">Разделы галереи пока не заполнены.</p>';
        return;
    }

    const sorted = [...sections].sort((a, b) => (Number(a.sortOrder) || 0) - (Number(b.sortOrder) || 0));

    let html = '';
    let hallIndex = 0;
    let inKitchenGrid = false;
    const usedAnchors = new Set();

    // Вешаем старые якоря на первый попавшийся блок каждого типа, чтобы ссылки из шапки не ломались
    const getAnchorId = (type) => {
        const map = { overview: 'gallery-overview', hall: 'gallery-halls', kitchen: 'gallery-kitchen' };
        const id = map[type];
        if (id && !usedAnchors.has(id)) {
            usedAnchors.add(id);
            return `id="${id}"`;
        }
        return '';
    };

    for (const sec of sorted) {
        if (sec.blockType !== 'kitchen' && inKitchenGrid) {
            html += '</div>';
            inKitchenGrid = false;
        }

        if (sec.blockType === 'overview') {
            const posterUrl = (sec.images && sec.images[0] && sec.images[0].imageUrl)
                ? escapeHtml(sec.images[0].imageUrl)
                : '/img/dish-placeholder.png';

            const videoHtml = sec.videoUrl
                ? `
                    <div class="overview-video-wrap">
                        <video class="overview-video"
                               autoplay
                               muted
                               loop
                               playsinline
                               poster="${posterUrl}">
                            <source src="${escapeHtml(sec.videoUrl)}" type="video/mp4">
                        </video>
                        <div class="overview-video-controls">
                            <button type="button" class="video-ctrl-btn" onclick="toggleOverviewPlay(this)">Пауза</button>
                            <button type="button" class="video-ctrl-btn" onclick="toggleOverviewMute(this)">Звук: выкл</button>
                        </div>
                    </div>
                `
                : buildPhotoGalleryHtml(sec);

            html += `
                <div class="showcase-overview" ${getAnchorId('overview')} data-slug="${escapeHtml(sec.slug)}">
                    ${videoHtml}
                    <div class="overview-text">
                        ${sec.subtitle ? `<span class="showcase-subtitle">${escapeHtml(sec.subtitle)}</span>` : ''}
                        ${sec.title ? `<h3 class="showcase-title">${escapeHtml(sec.title)}</h3>` : ''}
                        ${sec.leadText ? `<p class="showcase-lead">${escapeHtml(sec.leadText)}</p>` : ''}
                        ${sec.bodyText ? `<p class="showcase-body">${escapeHtml(sec.bodyText)}</p>` : ''}
                        ${sec.highlightText ? `<div class="showcase-highlight">${escapeHtml(sec.highlightText)}</div>` : ''}
                    </div>
                </div>
            `;
        } else if (sec.blockType === 'kitchen') {
            if (!inKitchenGrid) {
                html += `<div class="kitchen-grid" ${getAnchorId('kitchen')}>`;
                inKitchenGrid = true;
            }
            html += `
                <article class="kitchen-card" data-slug="${escapeHtml(sec.slug)}">
                    ${buildPhotoGalleryHtml(sec)}
                    ${buildTextFieldsHtml(sec)}
                </article>
            `;
        } else {
            html += `
                <article class="showcase-split ${hallIndex % 2 === 1 ? 'reverse' : ''}" ${getAnchorId('hall')} data-slug="${escapeHtml(sec.slug)}">
                    ${buildPhotoGalleryHtml(sec)}
                    ${buildTextFieldsHtml(sec)}
                </article>
            `;
            hallIndex++;
        }
    }

    if (inKitchenGrid) {
        html += '</div>';
    }

    container.innerHTML = html;
}

function selectGalleryThumb(thumbBtn) {
    const mediaBlock = thumbBtn.closest('.showcase-media');
    if (!mediaBlock) return;

    const mainImg = mediaBlock.querySelector('.showcase-main-photo');
    const captionEl = mediaBlock.querySelector('.showcase-photo-caption');

    mainImg.src = thumbBtn.dataset.src;
    mainImg.alt = thumbBtn.dataset.caption || '';

    if (captionEl) {
        captionEl.textContent = thumbBtn.dataset.caption || '';
        captionEl.style.display = thumbBtn.dataset.caption ? '' : 'none';
    }

    mediaBlock.querySelectorAll('.showcase-thumb').forEach(btn => btn.classList.remove('active'));
    thumbBtn.classList.add('active');
}

function toggleOverviewPlay(btn) {
    const video = btn.closest('.overview-video-wrap')?.querySelector('video');
    if (!video) return;

    if (video.paused) {
        video.play();
        btn.textContent = 'Пауза';
    } else {
        video.pause();
        btn.textContent = 'Смотреть';
    }
}

function toggleOverviewMute(btn) {
    const video = btn.closest('.overview-video-wrap')?.querySelector('video');
    if (!video) return;

    video.muted = !video.muted;
    btn.textContent = video.muted ? 'Звук: выкл' : 'Звук: вкл';
}

function openGalleryLightboxFromCard(wrapEl) {
    const img = wrapEl.querySelector('.showcase-main-photo');
    const caption = wrapEl.querySelector('.showcase-photo-caption');
    const lightbox = document.getElementById('galleryLightbox');
    if (!img || !lightbox) return;

    document.getElementById('lightboxImg').src = img.src;
    document.getElementById('lightboxCaption').textContent = caption ? caption.textContent : '';
    lightbox.classList.add('open');
}

function openDishLightbox(cardEl) {
    const img = cardEl.querySelector('.menu-img');
    const lightbox = document.getElementById('galleryLightbox');
    if (!img || !lightbox || img.style.visibility === 'hidden') return;

    const name = cardEl.querySelector('.dish-name')?.textContent || '';
    const cost = cardEl.querySelector('.dish-cost')?.textContent || '';
    const desc = cardEl.querySelector('.dish-desc')?.textContent || '';

    const header = [name, cost].filter(Boolean).join(' — ');
    document.getElementById('lightboxImg').src = img.src;
    document.getElementById('lightboxCaption').textContent = [header, desc].filter(Boolean).join('\n');
    lightbox.classList.add('open');
}
function closeGalleryLightbox(event) {
    const lightbox = document.getElementById('galleryLightbox');
    if (!lightbox) return;
    if (!event || event.target === lightbox) {
        lightbox.classList.remove('open');
    }
}

document.addEventListener('DOMContentLoaded', () => {
    fetchGallery();
});

async function fetchMainPhoto() {
    const hero = document.querySelector('.hero');
    if (!hero) return;

    try {
        const response = await fetch('/api/mainPhoto');
        if (!response.ok) return;
        const data = await response.json();
        if (data && data.imageUrl) {
            hero.style.backgroundImage = `url('${data.imageUrl}')`;
        }
    } catch (err) {
        console.warn('Не удалось загрузить заглавное фото:', err);
    }
}
async function fetchLogo() {
    const logoImgs = document.querySelectorAll('.logo-img');
    if (logoImgs.length === 0) return;

    try {
        const response = await fetch('/api/logo');
        if (!response.ok) return;
        const data = await response.json();
        if (data && data.imageUrl) {
            logoImgs.forEach(img => {
                img.src = data.imageUrl;
            });
        }
    } catch (err) {
        console.warn('Не удалось загрузить логотип:', err);
    }
}