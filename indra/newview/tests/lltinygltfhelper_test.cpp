/**
 * @file lltinygltfhelper_test.cpp
 * @brief Bounds for the production glTF texture-to-image lookup.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; version 2.1
 * of the License only.
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include <tiny_gltf.h>
#include <catch2/catch_test_macros.hpp>

#include <limits>

namespace LLTinyGLTFHelper
{
    const tinygltf::Image* getImageFromTextureIndex(const tinygltf::Model& model, S32 texture_index);
}

namespace
{
    TEST_CASE("lltinygltfhelper: missing and negative texture references have no image", "[lltinygltfhelper]")
    {
        tinygltf::Model model;
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, -1) == nullptr);
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, std::numeric_limits<S32>::min()) == nullptr);
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, 0) == nullptr);

        model.textures.resize(1);
        model.images.resize(1);
        model.textures[0].source = 0;
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, -1) == nullptr);
    }

    TEST_CASE("lltinygltfhelper: texture indices are bounded before reading their source", "[lltinygltfhelper]")
    {
        tinygltf::Model model;
        model.textures.resize(1);
        model.images.resize(1);
        model.textures[0].source = 0;
        for (S32 index : {1, 2, std::numeric_limits<S32>::max()})
        {
            CAPTURE(index);
            CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, index) == nullptr);
        }
    }

    TEST_CASE("lltinygltfhelper: image source indices are bounded before returning an image", "[lltinygltfhelper]")
    {
        tinygltf::Model model;
        model.textures.resize(1);
        model.images.resize(1);
        for (S32 source : {-1, std::numeric_limits<S32>::min(), 1, 2, std::numeric_limits<S32>::max()})
        {
            CAPTURE(source);
            model.textures[0].source = source;
            CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, 0) == nullptr);
        }
        model.images.clear();
        model.textures[0].source = 0;
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, 0) == nullptr);
    }

    TEST_CASE("lltinygltfhelper: valid references return the selected image after invalid references", "[lltinygltfhelper]")
    {
        tinygltf::Model model;
        model.textures.resize(2);
        model.images.resize(2);
        model.textures[0].source = 1;
        model.textures[1].source = 0;
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, -1) == nullptr);
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, 0) == &model.images[1]);
        CHECK(LLTinyGLTFHelper::getImageFromTextureIndex(model, 1) == &model.images[0]);
    }
}
