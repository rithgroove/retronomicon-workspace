#include "retronomicon/graphics/texture/texture_manager.h"

namespace retronomicon::graphics {
namespace {

template<class Asset>
TexturePtr getOrCreate(ITextureFactory& factory,
                       std::unordered_map<std::shared_ptr<Asset>, TexturePtr>& cache,
                       const std::shared_ptr<Asset>& asset) {
    if (!asset) return nullptr;
    const auto it = cache.find(asset);
    if (it != cache.end()) return it->second;

    auto texture = factory.createTexture(asset);
    if (texture) cache.emplace(asset, texture);
    return texture;
}

} // namespace

TexturePtr TextureManager::createTexture(std::shared_ptr<asset::ImageAsset> image) {
    return getOrCreate(m_factory, m_images, image);
}

TexturePtr TextureManager::createTexture(std::shared_ptr<asset::FontAsset> font) {
    return getOrCreate(m_factory, m_fonts, font);
}

void TextureManager::clear() {
    m_images.clear();
    m_fonts.clear();
}

} // namespace retronomicon::graphics
