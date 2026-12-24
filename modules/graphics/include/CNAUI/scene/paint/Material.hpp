// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/beans/Observable.hpp"

namespace cnaui::scene::paint
{
    /// What the surface of a Shape3D is made of. It is invalidated whenever it changes, so that the shapes that use it
    /// are drawn again.
    class Material : public beans::Observable
    {
    public:
        ~Material() override = default;

    protected:
        Material() = default;
        using Observable::fireInvalidation;
    };
}
