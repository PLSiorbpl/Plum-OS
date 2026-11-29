#pragma once
#include "Drivers/GPU/OpenPL/OpenPL.hpp"
#include "Drivers/GPU/OpenPL/texture.hpp"
#include "std/vector.hpp"

namespace AI {
    void main(int argc, char** argv);
    void setup_window(int width, int height);

    void vshader(const OpenPL::Shader::VS_ShaderIn *In, OpenPL::Shader::VS_ShaderOut *out, void *uniform);
    bool frshader(const OpenPL::Shader::FR_ShaderIN *In, OpenPL::Shader::FS_ShaderOut *out, void *uniform);

    extern OpenPL::Framebuffer framebuffer;
    extern OpenPL::Pipeline pipeline;
    extern OpenPL::Context ctx;
    extern OpenPL::Texture2D texture2_d;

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
    public:
        bool Open(const char* images, const char* labels);
        bool GetSample(uint32_t index, MNISTSample& sample) const;

        uint32_t size() const;
    };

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
        std::vector<float> values;
        int in = 0; int out = 0;

        void initialize(int in_neurons, int out_neurons, ActivationType activation_func);
        void forward(const std::vector<float> &in_vec);

        static float applyActivation(float val, ActivationType act);
        void Softmax();
    };

    class NeuralNetwork {
        std::vector<Layer> layers;
        int input = 0;
    public:
        void Initialize(int Input);
        void Add_layer(int Output, ActivationType activation);
        const std::vector<float> *Predict(const std::vector<float> &Input);
    };
}
