#define STB_IMAGE_IMPLEMENTATION
#include "model.h"
#include <stb_image.h>
#include <iostream>
#include <OpenEXR/ImfRgbaFile.h>
#include <OpenEXR/ImfArray.h>
#include <OpenEXR/ImfNamespace.h>
#include <Imath/half.h>
#include <Imath/ImathBox.h>

// Mesh 实现
Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures)
{
    this->vertices = vertices;
    this->indices = indices;
    this->textures = textures;

    setupMesh();
}

void Mesh::setupMesh()
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

    // 位置
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);

    // 法线
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, Normal));

    // 纹理坐标
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, TexCoords));

    glBindVertexArray(0);
}

void Mesh::Draw(Shader &shader)
{
    unsigned int diffuseNr = 1;
    for (unsigned int i = 0; i < textures.size(); i++)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        std::string number = std::to_string(diffuseNr++);
        std::string name = "texture_" + textures[i].type + number;
        shader.setInt(name.c_str(), i);
        glBindTexture(GL_TEXTURE_2D, textures[i].id);
    }

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glActiveTexture(GL_TEXTURE0);
}

// Model 实现
Model::Model(const char *path)
{
    loadModel(path);
}

void Model::loadModel(std::string path)
{
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(path,
                                             aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals | aiProcess_OptimizeMeshes | aiProcess_JoinIdenticalVertices);

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
    {
        std::cout << "ERROR::ASSIMP::" << importer.GetErrorString() << std::endl;
        return;
    }

    directory = path.substr(0, path.find_last_of("/\\"));

    // 调试输出
    std::cout << "Model loaded: " << path << std::endl;
    std::cout << "Meshes: " << scene->mNumMeshes << std::endl;
    for (unsigned int i = 0; i < scene->mNumMeshes; i++)
    {
        std::cout << "  Mesh " << i << ": " << scene->mMeshes[i]->mNumVertices << " vertices, "
                  << scene->mMeshes[i]->mNumFaces << " faces" << std::endl;
    }

    processNode(scene->mRootNode, scene);
}

void Model::processNode(aiNode *node, const aiScene *scene)
{
    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.push_back(processMesh(mesh, scene));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        processNode(node->mChildren[i], scene);
    }
}

Mesh Model::processMesh(aiMesh *mesh, const aiScene *scene)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;
        vertex.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);

        if (mesh->HasNormals())
        {
            vertex.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
        }

        if (mesh->mTextureCoords[0])
        {
            vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
        }
        else
        {
            vertex.TexCoords = glm::vec2(0.0f, 0.0f);
        }

        vertices.push_back(vertex);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
        {
            indices.push_back(face.mIndices[j]);
        }
    }

    if (mesh->mMaterialIndex >= 0)
    {
        aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
        std::vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

        // 加载法线贴图
        std::vector<Texture> normalMaps = loadMaterialTextures(material, aiTextureType_NORMALS, "normal");
        textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

        // 加载高光/粗糙度贴图
        std::vector<Texture> roughnessMaps = loadMaterialTextures(material, aiTextureType_SHININESS, "roughness");
        textures.insert(textures.end(), roughnessMaps.begin(), roughnessMaps.end());

        // 加载金属度/反射贴图
        std::vector<Texture> metalnessMaps = loadMaterialTextures(material, aiTextureType_REFLECTION, "metalness");
        textures.insert(textures.end(), metalnessMaps.begin(), metalnessMaps.end());
    }

    return Mesh(vertices, indices, textures);
}

std::vector<Texture> Model::loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName)
{
    std::vector<Texture> textures;
    for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str;
        mat->GetTexture(type, i, &str);
        std::string originalPath = std::string(str.C_Str());

        // 从路径中提取纯文件名
        size_t lastSlash = originalPath.find_last_of("/\\");
        std::string filename = (lastSlash != std::string::npos) ? originalPath.substr(lastSlash + 1) : originalPath;

        std::cout << "Loading texture: " << filename << " (from: " << originalPath << ")" << std::endl;

        // 纹理在 models 目录的同级 textures 目录中
        std::string texturePath = directory + "/../textures/" + filename;
        unsigned int textureID = TextureFromFile(texturePath.c_str(), "");

        if (textureID != 0)
        {
            textures.push_back({textureID, typeName, filename});
            std::cout << "Texture loaded successfully: " << filename << std::endl;
        }
        else
        {
            std::cout << "Failed to load texture: " << filename << std::endl;
        }
    }
    return textures;
}

unsigned int Model::TextureFromFile(const char *path, const std::string &directory)
{
    std::string filename = std::string(path);

    // 如果路径已经是绝对路径（包含盘符或Unix根目录），直接使用
    bool isAbsolute = false;
    if (filename.length() >= 2)
    {
        // Windows绝对路径：C:\ 或 C:/
        if ((filename[1] == ':' && (filename[2] == '\\' || filename[2] == '/')))
        {
            isAbsolute = true;
        }
        // Unix绝对路径：/开头
        else if (filename[0] == '/')
        {
            isAbsolute = true;
        }
    }

    if (!isAbsolute && !directory.empty())
    {
        filename = directory + '/' + filename;
    }

    std::cout << "TextureFromFile attempting to load: " << filename << std::endl;

    unsigned int textureID;
    glGenTextures(1, &textureID);

    // 检查文件扩展名是否为 .exr (不区分大小写)
    bool isEXR = false;
    size_t dotPos = filename.find_last_of(".");
    if (dotPos != std::string::npos)
    {
        std::string ext = filename.substr(dotPos);
        for (char &c : ext)
            c = std::tolower(c);
        if (ext == ".exr")
            isEXR = true;
    }

    if (isEXR)
    {
        try
        {
            // 使用 OpenEXR 加载 EXR 纹理
            Imf::RgbaInputFile file(filename.c_str());
            Imath::Box2i dw = file.dataWindow();
            int width = dw.max.x - dw.min.x + 1;
            int height = dw.max.y - dw.min.y + 1;
            
            Imf::Array2D<Imf::Rgba> pixels(height, width);
            file.setFrameBuffer(&pixels[0][0] - dw.min.x - dw.min.y * width, 1, width);
            file.readPixels(dw.min.y, dw.max.y);
            
            // 将半精度浮点像素转换为浮点数数组
            std::vector<float> floatData(width * height * 4);
            for (int y = 0; y < height; ++y)
            {
                for (int x = 0; x < width; ++x)
                {
                    int idx = (y * width + x) * 4;
                    floatData[idx] = pixels[y][x].r;
                    floatData[idx + 1] = pixels[y][x].g;
                    floatData[idx + 2] = pixels[y][x].b;
                    floatData[idx + 3] = pixels[y][x].a;
                }
            }
            
            glBindTexture(GL_TEXTURE_2D, textureID);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, floatData.data());
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            
            std::cout << "EXR texture loaded successfully: " << filename << " (" << width << "x" << height << ")" << std::endl;
        }
        catch (const std::exception &e)
        {
            std::cout << "Failed to load EXR texture at path: " << filename << " error: " << e.what() << std::endl;
            glDeleteTextures(1, &textureID);
            textureID = 0;
        }
    }
    else
    {
        // 使用 stb_image 加载普通纹理
        int width, height, nrComponents;
        unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
        if (data)
        {
            GLenum format;
            if (nrComponents == 1)
                format = GL_RED;
            else if (nrComponents == 3)
                format = GL_RGB;
            else if (nrComponents == 4)
                format = GL_RGBA;

            glBindTexture(GL_TEXTURE_2D, textureID);
            glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            stbi_image_free(data);
            std::cout << "Texture loaded successfully: " << filename << std::endl;
        }
        else
        {
            std::cout << "Texture failed to load at path: " << filename << std::endl;
            stbi_image_free(data);
            glDeleteTextures(1, &textureID);
            textureID = 0; // 确保失败时返回0
        }
    }

    return textureID;
}

void Model::Draw(Shader &shader)
{
    for (unsigned int i = 0; i < meshes.size(); i++)
    {
        meshes[i].Draw(shader);
    }
}
