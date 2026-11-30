#include "main.hpp"

namespace AI {
    void NeuralNetwork::Initialize(const int Input) {
        input = Input;
    }

    void NeuralNetwork::Add_layer(const int Output, const ActivationType activation) {
        int in = input;
        if (!layers.empty()) in = layers.back().out;
        layers.push_back(Layer{});
        layers.back().initialize(in, Output, activation);
    }

    const std::vector<float> *NeuralNetwork::Predict(const std::vector<float> &Input) {
        if (layers.empty()) return nullptr;
        if (Input.size() != input) return nullptr;

        layers[0].forward(Input);

        for (int l = 1; l < layers.size(); l++) {
            layers[l].forward(layers[l-1].values);
        }

        return &layers.back().values;
    }

    const std::vector<float> *NeuralNetwork::Train(const std::vector<float> &Input, const uint8_t label) {
        const auto output = Predict(Input);
        const auto delta = CalculateOutputDelta(*output, label);
        auto &last = layers.back();

        for (int i = 0; i < last.out; i++)
            last.deltas[i] = delta[i];

        for (int l = layers.size() - 2; l >= 0; l--) {
            auto &current = layers[l];
            auto &next = layers[l + 1];

            current.backpropagate(next);
        }

        for (int l = layers.size() - 1; l >= 0; l--) {
            auto &current = layers[l];
            auto &prev = l > 0 ? layers[l - 1].values : Input;

            current.Optimize(prev, 0.001f);
        }

        return output;
    }

    std::vector<float> NeuralNetwork::CalculateOutputDelta(const std::vector<float> &output, uint8_t label) {
        std::vector<float> loss;
        loss.resize(output.size());
        for (int i = 0; i < output.size(); i++) {
            loss[i] = output[i] - (i == label ? 1.0f : 0.0f);
        }

        return loss;
    }

    bool NeuralNetwork::IsCorrect(const std::vector<float> &output, const uint8_t label) {
        if (output.empty() || label >= output.size())
            return false;

        uint32_t predicted = 0;

        for (uint32_t i = 1; i < output.size(); i++) {
            if (output[i] > output[predicted])
                predicted = i;
        }

        return predicted == label;
    }
}
