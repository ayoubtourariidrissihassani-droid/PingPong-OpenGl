// ---------------------------------------------------------------
// TransformNode.h - un noeud du graphe de scene.
// Chaque noeud a une position et une rotation LOCALES, exprimees
// par rapport a son parent. La matrice monde d'un noeud est :
//     monde(noeud) = monde(parent) x local(noeud)
// Donc quand le parent bouge, tous ses enfants suivent, et chaque
// niveau ajoute son propre mouvement.
// ---------------------------------------------------------------
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct TransformNode
{
    glm::vec3 position = glm::vec3(0.0f);   // local position (relative to the parent)
    glm::vec3 rotation = glm::vec3(0.0f);   // local rotation in degrees (x, y, z)
    TransformNode* parent = nullptr;        // nullptr = child of the world

    // Transformation of this node only (translate, then rotate).
    glm::mat4 localMatrix() const
    {
        glm::mat4 m(1.0f);

        m = glm::translate(m, position);

        m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0, 1, 0));
        m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1, 0, 0));
        m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0, 0, 1));

        return m;
    }

    // Transformation of this node in the world: all the parents' movements
    // are composed, from the root down to this node.
    glm::mat4 worldMatrix() const
    {
        if (parent == nullptr)
            return localMatrix();

        return parent->worldMatrix() * localMatrix();
    }
};