#pragma once
#include <string>
#include <utility>
#include <vector>
#include <json/json.h>

struct GalleryImage {
    int id;
    int sectionId;
    std::string imageUrl;
    std::string caption;
    int sortOrder;

    GalleryImage(int id, int sectionId, std::string imageUrl, std::string caption, int sortOrder)
        : id(id),
        sectionId(sectionId),
        imageUrl(std::move(imageUrl)),
        caption(std::move(caption)),
        sortOrder(sortOrder) {
    }

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["sectionId"] = sectionId;
        ret["imageUrl"] = imageUrl;
        ret["caption"] = caption;
        ret["sortOrder"] = sortOrder;
        return ret;
    }
};

struct GallerySection {
    int id;
    std::string slug;
    std::string blockType;
    std::string subtitle;
    std::string title;
    std::string leadText;
    std::string bodyText;
    std::string highlightText;
    std::string videoUrl;
    int sortOrder;
    std::vector<GalleryImage> images;

    GallerySection(int id,
        std::string slug,
        std::string blockType,
        std::string subtitle,
        std::string title,
        std::string leadText,
        std::string bodyText,
        std::string highlightText,
        std::string videoUrl,
        int sortOrder,
        std::vector<GalleryImage> images = {})
        : id(id),
        slug(std::move(slug)),
        blockType(std::move(blockType)),
        subtitle(std::move(subtitle)),
        title(std::move(title)),
        leadText(std::move(leadText)),
        bodyText(std::move(bodyText)),
        highlightText(std::move(highlightText)),
        videoUrl(std::move(videoUrl)),
        sortOrder(sortOrder),
        images(std::move(images)) {
    }

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["slug"] = slug;
        ret["blockType"] = blockType;
        ret["subtitle"] = subtitle;
        ret["title"] = title;
        ret["leadText"] = leadText;
        ret["bodyText"] = bodyText;
        ret["highlightText"] = highlightText;
        ret["videoUrl"] = videoUrl;
        ret["sortOrder"] = sortOrder;

        Json::Value imagesJson(Json::arrayValue);
        for (const auto& img : images) {
            imagesJson.append(img.toJson());
        }
        ret["images"] = imagesJson;

        return ret;
    }
};