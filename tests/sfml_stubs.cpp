////////////////////////////////////////////////////////////
// boil2d — minimal SFML stubs for headless core tests.
//
// The smoke tests exercise engine logic (math, config, physics,
// particles, state stack) but must not touch the GPU, window
// system or file streams. These stubs satisfy the linker for
// the handful of sf:: symbols those translation units reference
// on unused code paths. Never call them from tests.
////////////////////////////////////////////////////////////
#include <SFML/Graphics.hpp>
#include <SFML/System/FileInputStream.hpp>

namespace sf
{

// ------------------------------------------------------------------ colors / blend
Color::Color() : r(0), g(0), b(0), a(255) {}
Color::Color(Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha)
: r(red), g(green), b(blue), a(alpha) {}

BlendMode::BlendMode()
: colorSrcFactor(BlendMode::One), colorDstFactor(BlendMode::Zero),
  colorEquation(BlendMode::Add), alphaSrcFactor(BlendMode::One),
  alphaDstFactor(BlendMode::Zero), alphaEquation(BlendMode::Add)
{
}

BlendMode::BlendMode(Factor sourceFactor, Factor destinationFactor, Equation blendEquation)
: colorSrcFactor(sourceFactor), colorDstFactor(destinationFactor),
  colorEquation(blendEquation), alphaSrcFactor(sourceFactor),
  alphaDstFactor(destinationFactor), alphaEquation(blendEquation)
{
}

const BlendMode BlendAlpha(BlendMode::SrcAlpha, BlendMode::OneMinusSrcAlpha, BlendMode::Add);
const BlendMode BlendAdd(BlendMode::SrcAlpha, BlendMode::One, BlendMode::Add);

// ------------------------------------------------------------------ vertex
Vertex::Vertex() : position(0.f, 0.f), color(255, 255, 255, 255), texCoords(0.f, 0.f) {}
Vertex::Vertex(const Vector2f& thePosition, const Color& theColor)
: position(thePosition), color(theColor), texCoords(0.f, 0.f) {}
Vertex::Vertex(const Vector2f& thePosition, const Vector2f& theTexCoords)
: position(thePosition), color(255, 255, 255, 255), texCoords(theTexCoords) {}

// ------------------------------------------------------------------ vertex array
VertexArray::VertexArray() : m_primitiveType(Points) {}
VertexArray::VertexArray(PrimitiveType type, std::size_t)
: m_primitiveType(type) {}

Vertex& VertexArray::operator[](std::size_t index) { return m_vertices[index]; }
const Vertex& VertexArray::operator[](std::size_t index) const { return m_vertices[index]; }

// ------------------------------------------------------------------ shapes
RenderStates::RenderStates()
: blendMode(), transform(), texture(nullptr), shader(nullptr)
{
}

const RenderStates RenderStates::Default;

Transform::Transform() {}

Transformable::Transformable() {}
Transformable::~Transformable() {}
void Transformable::setOrigin(float, float) {}
void Transformable::setPosition(float, float) {}

Shape::Shape() {}
Shape::~Shape() {}
void Shape::setFillColor(const Color&) {}
void Shape::draw(RenderTarget&, RenderStates) const {}

CircleShape::CircleShape(float, std::size_t) {}
std::size_t CircleShape::getPointCount() const { return 0; }
Vector2f CircleShape::getPoint(std::size_t) const { return Vector2f(); }

void VertexArray::setPrimitiveType(PrimitiveType type) { m_primitiveType = type; }
PrimitiveType VertexArray::getPrimitiveType() const { return m_primitiveType; }
void VertexArray::append(const Vertex& vertex) { m_vertices.push_back(vertex); }
std::size_t VertexArray::getVertexCount() const { return m_vertices.size(); }
void VertexArray::clear() { m_vertices.clear(); }
void VertexArray::resize(std::size_t vertexCount) { m_vertices.resize(vertexCount); }
void VertexArray::draw(RenderTarget&, RenderStates) const {}

// ------------------------------------------------------------------ misc unused paths
void RenderTarget::draw(const Drawable&, const RenderStates&) {}
void Sprite::setTextureRect(const IntRect&) {}
Vector2u Texture::getSize() const { return Vector2u(); }

// ------------------------------------------------------------------ file stream
FileInputStream::FileInputStream() : m_file(nullptr) {}
FileInputStream::~FileInputStream() {}
bool FileInputStream::open(const std::string&) { return false; }
Int64 FileInputStream::read(void*, Int64) { return -1; }
Int64 FileInputStream::seek(Int64) { return -1; }
Int64 FileInputStream::tell() { return -1; }
Int64 FileInputStream::getSize() { return -1; }

} // namespace sf
