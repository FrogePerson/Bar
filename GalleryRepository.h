#pragma once
#include "Gallery.h"
#include <vector>

class GalleryRepository {
public:
    static std::vector<GallerySection> SelectAllSections();
};
