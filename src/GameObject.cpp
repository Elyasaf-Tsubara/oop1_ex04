#include "GameObject.h"

#include <string>

void GameObject::draw(sf::RenderTarget& target, const sf::Texture& sprites,
                      float x, float y, float size, std::uint8_t opacity) const
{
    constexpr int imageSize = 512; // גודל תמונה אחת בקובץ
    constexpr int imagesPerRow = 3; // מספר התמונות בשורה
    const std::string symbols = "/!D#@+"; // סדר התמונות בקובץ
    const std::size_t index = symbols.find(symbol_); // חיפוש התמונה
    if (index == std::string::npos) return; // אין תמונה לתא ריק

    const int column = static_cast<int>(index) % imagesPerRow;
    const int row = static_cast<int>(index) / imagesPerRow;
    const sf::IntRect area({column * imageSize, row * imageSize},
                           {imageSize, imageSize}); // האזור המתאים בקובץ
    sf::Sprite picture(sprites, area); // תמונה זמנית שנוצרת בזמן הציור
    picture.setPosition({x, y});
    picture.setScale({size / imageSize, size / imageSize});
    picture.setColor(sf::Color(255, 255, 255, opacity));
    target.draw(picture);
}
