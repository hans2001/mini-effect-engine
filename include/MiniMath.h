#pragma once

#include <array>
#include <cmath>

namespace mini {

/**
 * @brief Small teaching-oriented 4x4 matrix type used in place of GLM.
 *
 * The project only needs identity, multiply, scale, rotateZ, translate, and
 * a pointer view for `glUniformMatrix4fv`, so this helper stays deliberately small.
 */
struct Mat4 {
    std::array<float, 16> data{};

    /** Construct the identity transform. */
    static Mat4 identity() {
        Mat4 matrix{};
        matrix.data[0] = 1.0f;
        matrix.data[5] = 1.0f;
        matrix.data[10] = 1.0f;
        matrix.data[15] = 1.0f;
        return matrix;
    }
};

/** Multiply two column-major 4x4 matrices. */
inline Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 result{};
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (int i = 0; i < 4; ++i) {
                sum += a.data[i * 4 + row] * b.data[column * 4 + i];
            }
            result.data[column * 4 + row] = sum;
        }
    }
    return result;
}

/** Prepend a scale transform to an existing matrix. */
inline Mat4 scale(const Mat4& source, float x, float y, float z) {
    Mat4 scaleMatrix = Mat4::identity();
    scaleMatrix.data[0] = x;
    scaleMatrix.data[5] = y;
    scaleMatrix.data[10] = z;
    return multiply(scaleMatrix, source);
}

/** Prepend a translation transform to an existing matrix. */
inline Mat4 translate(const Mat4& source, float x, float y, float z) {
    Mat4 translationMatrix = Mat4::identity();
    translationMatrix.data[12] = x;
    translationMatrix.data[13] = y;
    translationMatrix.data[14] = z;
    return multiply(translationMatrix, source);
}

/** Prepend a Z-axis rotation transform to an existing matrix. */
inline Mat4 rotateZ(const Mat4& source, float radians) {
    Mat4 rotationMatrix = Mat4::identity();
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    rotationMatrix.data[0] = c;
    rotationMatrix.data[4] = -s;
    rotationMatrix.data[1] = s;
    rotationMatrix.data[5] = c;
    return multiply(rotationMatrix, source);
}

/** View the matrix as a contiguous float array for OpenGL uniform upload. */
inline const float* valuePtr(const Mat4& matrix) {
    return matrix.data.data();
}

} // namespace mini
