#pragma once

// include this in every test, main() comes from the harness

#include <kerf/kerf.h>

#include <doctest.h>

#include "Image.h"
#include "SceneDump.h"
#include "TestApp.h"

#include <sstream>


namespace kerf::test {

// compares vectors and matrices by their largest component difference: CHECK(value == near(expected))
template <typename T>
struct Near {
    T value;
    float tolerance;
};

template <typename T>
Near<T> near(const T& value, float tolerance = 1e-4f)
{
    return { value, tolerance };
}

template <glm::length_t L>
bool operator==(const glm::vec<L, float>& actual, const Near<glm::vec<L, float>>& expected)
{
    return glm::all(glm::lessThanEqual(glm::abs(actual - expected.value), glm::vec<L, float>(expected.tolerance)));
}

// compares the turn, q and -q are equal
inline bool operator==(const glm::quat& actual, const Near<glm::quat>& expected)
{
    return glm::abs(glm::dot(actual, expected.value)) >= 1.0f - expected.tolerance;
}

inline bool operator==(const glm::mat4& actual, const Near<glm::mat4>& expected)
{
    for (int i = 0; i < 4; ++i)
    {
        if (!(actual[i] == near(expected.value[i], expected.tolerance)))
        {
            return false;
        }
    }
    return true;
}

inline bool operator==(float actual, const Near<float>& expected)
{
    return glm::abs(actual - expected.value) <= expected.tolerance;
}

} // namespace kerf::test


// print glm values in failed checks
namespace doctest {

template <glm::length_t L, typename T, glm::qualifier Q>
struct StringMaker<glm::vec<L, T, Q>> {
    static String convert(const glm::vec<L, T, Q>& value)
    {
        std::ostringstream out;
        for (glm::length_t i = 0; i < L; ++i)
        {
            out << (i == 0 ? "(" : ", ") << value[i];
        }
        out << ")";
        return out.str().c_str();
    }
};

template <>
struct StringMaker<glm::quat> {
    static String convert(const glm::quat& value)
    {
        std::ostringstream out;
        out << "quat(w " << value.w << ", x " << value.x << ", y " << value.y << ", z " << value.z << ")";
        return out.str().c_str();
    }
};

template <>
struct StringMaker<glm::mat4> {
    static String convert(const glm::mat4& value)
    {
        std::ostringstream out;
        for (int row = 0; row < 4; ++row)
        {
            out << "\n    ";
            for (int column = 0; column < 4; ++column)
            {
                out << value[column][row] << " ";
            }
        }
        return out.str().c_str();
    }
};

template <typename T>
struct StringMaker<kerf::test::Near<T>> {
    static String convert(const kerf::test::Near<T>& value)
    {
        return String("near ") + toString(value.value);
    }
};

} // namespace doctest
