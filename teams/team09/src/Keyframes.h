#pragma once

#include <string>
#include <vector>

namespace team09 {

class Keyframes {
public:
    void load(const std::string& path);
    float valueAt(float time) const;
    int count() const { return static_cast<int>(keys_.size()); }

private:
    struct Key {
        float time, value;
    };

    void useDefaults();

    std::vector<Key> keys_;
};

}  // namespace team09
