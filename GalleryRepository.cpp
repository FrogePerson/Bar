#include "GalleryRepository.h"
#include <drogon/drogon.h>
#include <unordered_map>

std::vector<GallerySection> GalleryRepository::SelectAllSections() {
    auto client = drogon::app().getDbClient();

    auto sectionsRes = client->execSqlSync(
        "SELECT id, slug, block_type, subtitle, title, lead_text, body_text, highlight_text, video_url, sort_order "
        "FROM gallery_sections "
        "ORDER BY sort_order ASC, id ASC"
    );

    std::vector<GallerySection> sections;
    sections.reserve(sectionsRes.size());

    std::unordered_map<int, size_t> idToIndex;
    for (const auto& row : sectionsRes) {
        int id = row["id"].as<int>();
        idToIndex[id] = sections.size();

        sections.emplace_back(
            id,
            row["slug"].as<std::string>(),
            row["block_type"].as<std::string>(),
            row["subtitle"].isNull() ? "" : row["subtitle"].as<std::string>(),
            row["title"].as<std::string>(),
            row["lead_text"].isNull() ? "" : row["lead_text"].as<std::string>(),
            row["body_text"].isNull() ? "" : row["body_text"].as<std::string>(),
            row["highlight_text"].isNull() ? "" : row["highlight_text"].as<std::string>(),
            row["video_url"].isNull() ? "" : row["video_url"].as<std::string>(),
            row["sort_order"].as<int>()
        );
    }

    if (sections.empty()) {
        return sections;
    }

    auto imagesRes = client->execSqlSync(
        "SELECT id, section_id, image_url, caption, sort_order "
        "FROM gallery_images "
        "ORDER BY sort_order ASC, id ASC"
    );

    for (const auto& row : imagesRes) {
        int sectionId = row["section_id"].as<int>();
        auto it = idToIndex.find(sectionId);
        if (it == idToIndex.end()) continue;

        sections[it->second].images.emplace_back(
            row["id"].as<int>(),
            sectionId,
            row["image_url"].isNull() ? "/img/dish-placeholder.png" : row["image_url"].as<std::string>(),
            row["caption"].isNull() ? "" : row["caption"].as<std::string>(),
            row["sort_order"].as<int>()
        );
    }

    return sections;
}

bool GalleryRepository::AddSection(GallerySection& section) {
    auto client = drogon::app().getDbClient();
    auto trans = client->newTransaction();

    auto secRes = trans->execSqlSync(
        "INSERT INTO gallery_sections "
        "(slug, block_type, subtitle, title, lead_text, body_text, highlight_text, video_url, sort_order) "
        "VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9) "
        "RETURNING id",
        section.slug,
        section.blockType,
        section.subtitle,
        section.title,
        section.leadText,
        section.bodyText,
        section.highlightText,
        section.videoUrl,
        section.sortOrder
    );

    if (secRes.empty()) {
        trans->rollback();
        return false;
    }

    section.id = secRes[0]["id"].as<int>();

    for (auto& img : section.images) {
        img.sectionId = section.id;
        auto imgRes = trans->execSqlSync(
            "INSERT INTO gallery_images (section_id, image_url, caption, sort_order) "
            "VALUES ($1, $2, $3, $4) "
            "RETURNING id",
            img.sectionId, img.imageUrl, img.caption, img.sortOrder
        );
        if (!imgRes.empty()) {
            img.id = imgRes[0]["id"].as<int>();
        }
    }

    return true;
}

bool GalleryRepository::UpdateSection(const GallerySection& section) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "UPDATE gallery_sections "
        "SET slug = $1, block_type = $2, subtitle = $3, title = $4, "
        "    lead_text = $5, body_text = $6, highlight_text = $7, "
        "    video_url = $8, sort_order = $9 "
        "WHERE id = $10",
        section.slug,
        section.blockType,
        section.subtitle,
        section.title,
        section.leadText,
        section.bodyText,
        section.highlightText,
        section.videoUrl,
        section.sortOrder,
        section.id
    );
    return res.affectedRows() > 0;
}

bool GalleryRepository::DeleteSection(int id) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync("DELETE FROM gallery_sections WHERE id = $1", id);
    return res.affectedRows() > 0;
}

bool GalleryRepository::AddImage(GalleryImage& image) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "INSERT INTO gallery_images (section_id, image_url, caption, sort_order) "
        "VALUES ($1, $2, $3, $4) "
        "RETURNING id",
        image.sectionId, image.imageUrl, image.caption, image.sortOrder
    );

    if (res.empty()) {
        return false;
    }

    image.id = res[0]["id"].as<int>();
    return true;
}

bool GalleryRepository::UpdateImage(const GalleryImage& image) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "UPDATE gallery_images "
        "SET image_url = CASE WHEN $1 <> '' THEN $1 ELSE image_url END, "
        "    caption = $2, "
        "    sort_order = $3 "
        "WHERE id = $4",
        image.imageUrl, image.caption, image.sortOrder, image.id
    );
    return res.affectedRows() > 0;
}

bool GalleryRepository::DeleteImage(int imageId) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync("DELETE FROM gallery_images WHERE id = $1", imageId);
    return res.affectedRows() > 0;
}