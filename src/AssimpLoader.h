// ---------------------------------------------------------------
// AssimpLoader.h - loads a 3D model (.obj, .fbx, .glb ...) with Assimp.
//
// The model keeps the colors of its materials (the .mtl file for an .obj),
// so a blue table stays blue and a red racket stays red.
//
// Usage:
//     Model table;
//     chargerModele("assets/table.obj", table);   // returns true if OK
// ---------------------------------------------------------------
#pragma once

#include "Mesh.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

// one part of a model = all the triangles that share one material (one color)
struct SubMesh
{
    Mesh* mesh;     // never deleted: the program frees everything when it closes
    glm::vec3 color;
};

struct Model
{
    std::vector<SubMesh> parts;
    glm::vec3 center{ 0.0f };   // middle of the model (before any scaling)
    glm::vec3 size{ 1.0f };   // width, height, depth of the model (before any scaling)
    bool      loaded = false;

    float biggestSize() const { return std::max(size.x, std::max(size.y, size.z)); }
};

inline bool chargerModele(const std::string& chemin, Model& modele)
{
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(chemin,
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_PreTransformVertices);   // applies the positions stored in the file

    if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)) {
        std::cout << "Assimp error (" << chemin << "): " << importer.GetErrorString() << std::endl;
        return false;
    }

    glm::vec3 lo(1e9f);
    glm::vec3 hi(-1e9f);
    int triangles = 0;

    for (unsigned m = 0; m < scene->mNumMeshes; m++)
    {
        const aiMesh* mesh = scene->mMeshes[m];
        std::vector<Vertex> sommets;

        for (unsigned f = 0; f < mesh->mNumFaces; f++)
        {
            const aiFace& face = mesh->mFaces[f];
            if (face.mNumIndices != 3) continue;

            for (unsigned k = 0; k < 3; k++)
            {
                unsigned i = face.mIndices[k];
                Vertex v;
                v.position = glm::vec3(mesh->mVertices[i].x,
                    mesh->mVertices[i].y,
                    mesh->mVertices[i].z);
                if (mesh->HasNormals())
                    v.normale = glm::vec3(mesh->mNormals[i].x,
                        mesh->mNormals[i].y,
                        mesh->mNormals[i].z);
                if (mesh->HasTextureCoords(0))
                    v.texture = glm::vec2(mesh->mTextureCoords[0][i].x,
                        mesh->mTextureCoords[0][i].y);

                lo = glm::min(lo, v.position);
                hi = glm::max(hi, v.position);
                sommets.push_back(v);
            }
        }
        if (sommets.empty()) continue;

        // color of the material (Kd line of the .mtl file)
        aiColor3D c(0.8f, 0.8f, 0.8f);
        if (mesh->mMaterialIndex < scene->mNumMaterials)
            scene->mMaterials[mesh->mMaterialIndex]->Get(AI_MATKEY_COLOR_DIFFUSE, c);

        triangles += (int)sommets.size() / 3;

        SubMesh part;
        part.mesh = new Mesh(sommets);    // no indices -> drawn with glDrawArrays
        part.color = glm::vec3(c.r, c.g, c.b);
        modele.parts.push_back(part);
    }

    if (modele.parts.empty()) {
        std::cout << "Model is empty: " << chemin << std::endl;
        return false;
    }

    modele.center = (lo + hi) * 0.5f;
    modele.size = hi - lo;
    modele.loaded = true;

    std::cout << "Model loaded: " << chemin << " | " << triangles << " triangles | "
        << modele.parts.size() << " color(s) | size "
        << modele.size.x << " x " << modele.size.y << " x " << modele.size.z << std::endl;
    return true;
}
