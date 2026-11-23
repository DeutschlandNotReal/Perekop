#include "./internal.hpp"

#include <PK/Render/scene.hpp>
#include <PK/Render/window.hpp>
#include <PK/Util/file.hpp>
#include <PK/debug.hpp>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>

using std::string;
using namespace pk;

typedef void (*GLGenT)(i32, u32*);
typedef void (*GLDelT)(i32, const u32*);

struct glSetter { GLGenT* gen{nullptr}; GLDelT* del{nullptr}; };
template <typename T> glSetter setter;

template<> glSetter setter<VtxArray>   {&glGenVertexArrays, &glDeleteVertexArrays};
template<> glSetter setter<Buffer>      {&glGenBuffers, &glDeleteBuffers};
template<> glSetter setter<Texture>     {&glGenTextures, &glDeleteTextures}; 
template<> glSetter setter<Framebuffer> {&glGenFramebuffers, &glDeleteFramebuffers};
template<> glSetter setter<Renderbuffer>{&glGenRenderbuffers, &glDeleteRenderbuffers};

template <typename T> T glResource<T>::create() {
    T item;
    (*setter<T>.gen)(1, &item.index);
    return item;
}

template <typename T> glResource<T>::~glResource() {
    if (index) (*setter<T>.del)(1, &index);
    index = 0;
}

template <typename T> glResource<T>::glResource(glResource&& from) noexcept {
    exchange(index, from.index, 0);
}

template <typename T> glResource<T>& glResource<T>::operator=(glResource&& from) noexcept {
    if (index) (*setter<T>.del)(1, &index);
    exchange(index, from.index, 0);
    return *this;
}

VtxArray::Builder& VtxArray::Builder::setBD(u32 bind, u32 div) noexcept {
    binding = bind;
    offset = 0;
    glVertexBindingDivisor(bind, div);
    return *this;
}

namespace {
    void SetupAttribute(u32 &index, u64 &offset, u32 bind, u32 size) noexcept {
        glVertexAttribBinding(index, bind);
        glEnableVertexAttribArray(index++);
        offset += size;
    }
}

VtxArray::Builder& VtxArray::Builder::vec(i32 n) noexcept {
    glVertexAttribFormat(index, n, GL_FLOAT, GL_FALSE, offset);
    SetupAttribute(index, offset, binding, sizeof(f32) * n);
    return *this;
}

VtxArray::Builder& VtxArray::Builder::uvec(i32 n) noexcept {
    glVertexAttribIFormat(index, n, GL_UNSIGNED_INT, offset);
    SetupAttribute(index, offset, binding, sizeof(u32) * n);
    return *this;
}

VtxArray::Builder& VtxArray::Builder::ivec(i32 n) noexcept {
    glVertexAttribIFormat(index, n, GL_INT, offset);
    SetupAttribute(index, offset, binding, sizeof(i32) * n);
    return *this;
}

VtxArray::Builder& VtxArray::Builder::mat(i32 n) noexcept {
    for (i32 i{0}; i<n; i++) this->vec(n);

    return *this;
}


void VtxArray::bind() noexcept { glBindVertexArray(index); }

void VtxArray::bindBuffer(u32 bind, const Buffer& buf, BufferTar target, size_t stride) noexcept {
    switch (target) {
        case BufferTar::element: 
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buf.getIndex());
            break;
    
        case BufferTar::array:
            glBindVertexBuffer(bind, buf.getIndex(), 0, (GLsizei) stride);
            break;
    }
}

void Buffer::upload(BufferTar target, BufferUse usage, span<> data) noexcept {
    glBindBuffer((GLenum) target, index);
    glBufferData((GLenum) target, data.size(), data.begin(), (GLenum) usage);
}

namespace {
    void compileShaderStage(u32& index, std::string_view src, ShaderType type) {
        index = glCreateShader((GLenum) type);

        const char* data{src.data()}; i32 size{(i32) src.length()};

        glShaderSource(index, 1, &data, &size);
        glCompileShader(index);

        i32 ok;
        glGetShaderiv(index, GL_COMPILE_STATUS, &ok);

        if (!ok) {
            char log[4096];
            glGetShaderInfoLog(index, sizeof(log), nullptr, log);

            warn(std::format("{} shader stage failed to compile: \n{}", type == ShaderType::vertex ? "Vertex" : "Fragment", log));
        }
    }
}

ShaderStage::ShaderStage(ShaderType type, const path& path) noexcept {
    string src = readFile(path);

    compileShaderStage(index, src, type);
}

ShaderStage::ShaderStage(ShaderType type, std::string_view src) noexcept {
    compileShaderStage(index, src, type);
}

Shader::Shader(std::initializer_list<ShaderStage> stages) noexcept {
    index = glCreateProgram();

    for (const ShaderStage& stage : stages)
        glAttachShader(index, stage.getIndex());

    glLinkProgram(index);

    i32 success;
    glGetProgramiv(index, GL_LINK_STATUS, &success);

    if (!success) {
        char log[4096];
        glGetProgramInfoLog(index, 4096, nullptr, log);
        warn(std::format("Shader failed to link: \n{}", log));
    }
}

void Shader::use() const noexcept {
    glUseProgram(index);
}

Shader::uniform::uniform(u32 prog, std::string_view name, std::source_location loc) noexcept: program(prog) {
    index = (u32) glGetUniformLocation(prog, name.data());

    if (index == ~0u) warn(std::format("Cannot find uniform {}", name), loc);
};

i32 Shader::uniform::operator=(i32 val) noexcept {
    glUniform1i(index, val); return val;
}

f32 Shader::uniform::operator=(f32 val) noexcept {
    glUniform1f(index, val); return val;
}

vec2 Shader::uniform::operator=(vec2 val) noexcept {
    glUniform2fv(index, 1, &val.x); return val;
}

vec3 Shader::uniform::operator=(vec3 val) noexcept {
    glUniform3fv(index, 1, &val.x); return val;
}

vec4 Shader::uniform::operator=(vec4 val) noexcept {
    glUniform4fv(index, 1, &val.x); return val;
}

mat3 Shader::uniform::operator=(mat3 val) noexcept {
    glUniformMatrix3fv(index, 1, GL_FALSE, &val[0][0]); return val;
}

mat4 Shader::uniform::operator=(mat4 val) noexcept {
    glUniformMatrix4fv(index, 1, GL_FALSE, &val[0][0]); return val;
}

Shader::uniform Shader::getUniform(std::string_view name, std::source_location loc) const noexcept {
    return {index, name, loc};
}

void Shader::setTexture(std::string_view name, unsigned slot, glRefference<Texture> texture) noexcept {
    glUseProgram(index);
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, texture.getIndex());
    glUniform1i(glGetUniformLocation(index, name.data()), (GLint)slot);
}

Texture::Texture(const path& path) noexcept {
    i32 channels;
    u8* data = stbi_load(path.string().c_str(), &size.x, &size.y, &channels, 0);

    if (!data) {
        warn(std::format("No texture file {} found", path.string()));
        return;
    }

    i32 format = channels == 1 ? GL_RED : channels == 3 ? GL_RGB : GL_RGBA;

    glGenTextures(1, &index);
    glBindTexture(GL_TEXTURE_2D, index);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, size.x, size.y, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
}

void Texture::allocate(ivec2 dims, u32 format) {
    size = dims;

    glBindTexture(GL_TEXTURE_2D, index);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        format,
        dims.x,
        dims.y,
        0,
        GL_RGBA,
        GL_FLOAT,
        nullptr
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void Scene::draw(Scene::DrawType dmode, i32 n, Scene::Primitive pmode) noexcept {
    switch (dmode) {
        case Scene::DrawType::elem: glDrawElements(
            (GLenum) pmode, n, GL_UNSIGNED_INT, nullptr
        ); break;

        case Scene::DrawType::array: glDrawArrays(
            (GLenum) pmode, 0, n
        ); break;
    }
}

void Scene::drawInstanced(Scene::DrawType dmode, i32 n, i32 entities, Scene::Primitive pmode) noexcept {
    switch (dmode) {
        case Scene::DrawType::elem: glDrawElementsInstanced(
            (GLenum) pmode, n, GL_UNSIGNED_INT, nullptr, entities
        ); break;

        case Scene::DrawType::array: glDrawArraysInstanced(
            (GLenum) pmode, 0, n, entities
        ); break;
    }
}

void Scene::setMode(Scene::Raster mode) { glPolygonMode(GL_FRONT_AND_BACK, (GLenum)mode); }
void Scene::fill(vec4 colour) noexcept { glClearColor(colour.x, colour.y, colour.z, colour.w); }
void Scene::clear(i32 flags) noexcept { glClear((GLbitfield)flags); }
void Scene::swap() noexcept { if (window) glfwSwapBuffers(*window); }

void Scene::viewport(ivec2 d) noexcept {
    glDrawBuffer(GL_BACK);
    glViewport(0, 0, d.x, d.y);
}

void Scene::viewport(ivec2 o, ivec2 d) noexcept {
    glDrawBuffer(GL_BACK);
    glViewport(o.x, o.y, d.x, d.y);
}

void Framebuffer::bind() const noexcept {
    glBindFramebuffer(GL_FRAMEBUFFER, index);
}

void Framebuffer::attach(Texture& texture, u32 slot) {
    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_COLOR_ATTACHMENT0 + slot,
        GL_TEXTURE_2D,
        texture.getIndex(),
        0
    );
}

void Framebuffer::attach(Renderbuffer& rb) {
    glFramebufferRenderbuffer(
        GL_FRAMEBUFFER,
        GL_DEPTH_STENCIL_ATTACHMENT,
        GL_RENDERBUFFER,
        rb.getIndex()
    );
}

bool Framebuffer::complete() const noexcept {
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

void Perekop::initRender() {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    Mesh::VAO = VtxArray::create();
    Mesh::VAO.config()
        .vec(3) // pos
        .vec(3) // nor
        .vec(2) // uv
    ();
}

template class pk::glResource<VtxArray>;
template class pk::glResource<Buffer>;
template class pk::glResource<Texture>;
template class pk::glResource<Framebuffer>;
template class pk::glResource<Renderbuffer>;