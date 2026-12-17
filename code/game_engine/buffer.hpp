#pragma once

#include "graphics/opengl/buffer_enums.hpp"
#include "graphics/opengl/object.hpp"

class Buffer final : public graphics::opengl::Object
{
public:
    void  create() override;
    void destroy() override;

    void storage(std::span<const std::byte> data, graphics::opengl::buffer_storage storage) const;
    void  update(std::span<const std::byte> data, graphics::opengl::GLintptr offset) const;
};
