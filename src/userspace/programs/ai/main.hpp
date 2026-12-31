#pragma once
#include "drivers/video/openpl/OpenPL.hpp"
#include "drivers/video/openpl/texture.hpp"
#include "std/vector.hpp"

namespace AI {
    void main(int argc, char** argv);
    void setup_window(int width, int height);

    void vshader(const OpenPL::Shader::VS_ShaderIn *In, OpenPL::Shader::VS_ShaderOut *out, void *uniform);
    bool frshader(const OpenPL::Shader::FR_ShaderIN *In, OpenPL::Shader::FS_ShaderOut *out, void *uniform);

    extern OpenPL::Framebuffer framebuffer;
    extern OpenPL::Pipeline pipeline;
    extern OpenPL::Context ctx;
    extern OpenPL::Texture2D texture_image;
    extern OpenPL::Texture2D texture_out;

    struct MNISTSample {
        uint8_t pixels[784];
        uint8_t label;
    };

    class MNISTDataset {
        bool init = false;
        int fd_images = -1;
        int fd_labels = -1;

        uint32_t count = 0;
        uint32_t width = 0;
        uint32_t height = 0;
        uint8_t *cache_img = nullptr;
        uint8_t *cache_lab = nullptr;
    public:
        bool Open(const char* images, const char* labels);
        void Close();
        bool GetSample(uint32_t index, MNISTSample& sample) const;

        uint32_t size() const;
    };

    extern MNISTDataset mnist_dataset;

    enum class ActivationType : uint8_t {
        None,
        ReLU,
        Sigmoid,
        Tanh,
        Softmax
    };

    class Layer {
        std::vector<float> weights;
        std::vector<float> biases;
        std::vector<float> pre_values;
        ActivationType activation = ActivationType::ReLU;

    public:
        std::vector<float> deltas;
        std::vector<float> values;
        int in = 0; int out = 0;

        void initialize(int in_neurons, int out_neurons, ActivationType activation_func);
        void forward(const std::vector<float> &in_vec);
        void backpropagate(const Layer &next);
        void Optimize(const std::vector<float> &input, float learning_rate);

        static float applyActivation(float val, ActivationType act);
        static float applyActivationDerivative(float val, ActivationType act);
        void Softmax();
    };

    class NeuralNetwork {
        std::vector<Layer> layers;
        int input = 0;
        static std::vector<float> CalculateOutputDelta(const std::vector<float> &output, uint8_t label);
    public:
        void Initialize(int Input);
        void Add_layer(int Output, ActivationType activation);
        const std::vector<float> *Predict(const std::vector<float> &Input);
        const std::vector<float> *Train(const std::vector<float> &Input, uint8_t label);
        static bool IsCorrect(const std::vector<float> &output, uint8_t label);
    };

    extern NeuralNetwork net;
}
