#ifndef SHADER_H
#define SHADER_H

#include <GL/glew.h>
#include <string>
#include <glm/glm.hpp>

class Shader
{
public:
    unsigned int ID; // 着色器程序的 ID

    // 构造函数：从文件读取并编译着色器
    Shader(const char *vertexPath, const char *fragmentPath);

    // 使用这个着色器程序
    void use();

    // 设置 uniform 变量的工具函数
    void setBool(const std::string &name, bool value) const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;
    void setMat4(const std::string &name, const glm::mat4 &mat) const;

private:
    // 检查着色器编译/链接错误的辅助函数
    void checkCompileErrors(unsigned int shader, std::string type);
};

#endif
