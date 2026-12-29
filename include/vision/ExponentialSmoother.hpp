#pragma once

#include <optional>
#include <stdexcept>

namespace vision {

template <typename T>
class ExponentialSmoother {
public:
    explicit ExponentialSmoother(double weight = 0.25) : weight_(weight) {
        if (weight_ <= 0.0 || weight_ > 1.0) {
            throw std::invalid_argument("Smoothing weight must be in (0, 1].");
        }
    }

    T update(const T& sample) {
        if (!value_) {
            value_ = sample;
        } else {
            *value_ = *value_ * (1.0 - weight_) + sample * weight_;
        }
        return *value_;
    }

    void reset() noexcept {
        value_.reset();
    }

private:
    double weight_;
    std::optional<T> value_;
};

}  // namespace vision
