#pragma once
#include "Gallery.h"
#include <vector>

class GalleryRepository {
public:
    static std::vector<GallerySection> SelectAllSections();
    static bool AddSection(GallerySection& section);
    static bool UpdateSection(const GallerySection& section);
    static bool DeleteSection(int id);

    static bool AddImage(GalleryImage& image);
    static bool UpdateImage(const GalleryImage& image);
    static bool DeleteImage(int imageId);
};