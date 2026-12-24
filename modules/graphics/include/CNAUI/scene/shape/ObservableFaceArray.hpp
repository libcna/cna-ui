// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/ObservableIntegerArray.hpp"

namespace cnaui::scene::shape
{
    /// The faces of a TriangleMesh: for each corner of each triangle the indices its VertexFormat names.
    class ObservableFaceArray : public collections::ObservableIntegerArray
    {
    };
}
