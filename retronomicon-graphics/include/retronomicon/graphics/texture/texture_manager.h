#pragma once

#include "retronomicon/graphics/texture/i_texture_factory.h"
#include <unordered_map>

namespace retronomicon::graphics {

// One cache per graphics context. Clear it before destroying the device.
class TextureManager : public ITextureFactory {
public:
    explicit TextureManager(ITextureFactory& factory) : m_factory(factory) {}

    TexturePtr createTexture(std::shared_ptr<asset::ImageAsset> image) override;
    TexturePtr createTexture(std::shared_ptr<asset::FontAsset> font) override;
    void clear();

private:
    ITextureFactory& m_factory;
    std::unordered_map<std::shared_ptr<asset::ImageAsset>, TexturePtr> m_images;
    std::unordered_map<std::shared_ptr<asset::FontAsset>, TexturePtr> m_fonts;
};

} // namespace retronomicon::graphics
