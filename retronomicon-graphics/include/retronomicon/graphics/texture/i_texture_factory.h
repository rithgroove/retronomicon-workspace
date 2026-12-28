#pragma once

#include "retronomicon/graphics/texture/texture.h"

namespace retronomicon::asset {
class ImageAsset;
class FontAsset;
}

namespace retronomicon::graphics {

class ITextureFactory {
public:
    virtual ~ITextureFactory() = default;
    virtual TexturePtr createTexture(std::shared_ptr<asset::ImageAsset> image) = 0;
    virtual TexturePtr createTexture(std::shared_ptr<asset::FontAsset> font) = 0;
};

} // namespace retronomicon::graphics
