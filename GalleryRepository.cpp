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