#include "main.hpp"

#include "std/math.hpp"
#include "std/noise.hpp"
#include "std/printf.hpp"

namespace AI {
    void Layer::initialize(int in_neurons, int out_neurons, ActivationType activation_func) {
        in = in_neurons; out = out_neurons;
        activation = activation_func;
        weights.resize(in * out);
        biases.resize(out);
        values.resize(out);
        pre_values.resize(out);
        deltas.resize(out);

        std::random rng(67);

        float scale = std::sqrt(6.0f / (in + out));

        if (activation == ActivationType::ReLU)
            scale = std::sqrt(6.0f / in);

        for (auto &w : weights)
            w = (rng.fget() * 2.0f - 1.0f) * scale;

        for (auto &b : biases)
            b = 0.0f;
    }

    void Layer::forward(const std::vector<float> &in_vec) {
        if (in_vec.size() != in)
            return;

        for (int n = 0; n < out; n++) { // for every neuron
            auto &neuron = pre_values[n];
            neuron = biases[n];

            for (int w = 0; w < in; w++) { // for every input
                const auto weight = weights[(n * in) + w];
                const auto input = in_vec[w];

                neuron += weight * input;
            }
        }

        if (activation == ActivationType::Softmax)
            Softmax();
        else {
            for (int n = 0; n < out; n++) {
                values[n] = applyActivation(pre_values[n], activation);
            }
        }
    }

    void Layer::backpropagate(const Layer &next) {
        for (int j = 0; j < out; j++) {
            const float z = pre_values[j];
            auto &delta = deltas[j];
            float d = 0;

            for (int k = 0; k < next.out; k++) {
                const auto weight = next.weights[k * out + j];
                d += weight * next.deltas[k];
            }
            delta = applyActivationDerivative(z, activation) * d;
        }
    }

    void Layer::Optimize(const std::vector<float> &input, const float learning_rate) {
        if (input.size() != in)
            return;

        for (int j = 0; j < out; j++) {
            const float delta = deltas[j];
            biases[j] -= learning_rate * delta;

            for (int i = 0; i < in; i++) {
                auto &weight = weights[j * in + i];
                weight -= learning_rate * delta * input[i];
            }
        }
    }

    float Layer::applyActivation(const float val, const ActivationType act) {
        switch (act) {
            case ActivationType::None: return val;
            case ActivationType::ReLU: return std::max(0.0f, val);
            case ActivationType::Sigmoid: return 1.0f / (1.0f + std::exp(-val));
            case ActivationType::Softmax: return val;
            case ActivationType::Tanh: return (std::exp(val)-std::exp(-val))/(std::exp(val)+std::exp(-val));
            default:
                return val;
        }
    }

    float Layer::applyActivationDerivative(const float val, const ActivationType act) {
        switch (act) {
            case ActivationType::None: return 1.0f;
            case ActivationType::ReLU: return val > 0.0f ? 1.0f : 0.0f;
            case ActivationType::Sigmoid: {
                const float s = 1.0f / (1.0f + std::exp(-val));
                return s * (1.0f - s);
            }
            case ActivationType::Tanh: {
                const float t = (std::exp(val) - std::exp(-val)) / (std::exp(val) + std::exp(-val));
                return 1.0f - t * t;
            }
            case ActivationType::Softmax: return 1.0f;
            default: return 1.0f;
        }
    }

    void Layer::Softmax() {
        float max_value = pre_values[0];

        for (int i = 1; i < out; i++)
            max_value = std::max(max_value, pre_values[i]);

        float sum = 0.0f;

        for (int i = 0; i < out; i++) {
            values[i] = std::exp(pre_values[i] - max_value);
            sum += values[i];
        }

        for (int i = 0; i < out; i++)
            values[i] /= sum;
    }
}
