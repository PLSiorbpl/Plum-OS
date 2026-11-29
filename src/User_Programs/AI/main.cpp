#include "main.hpp"

#include "arch/x86_64/syscall/syscall.h"
#include "std/noise.hpp"
#include "std/printf.hpp"
#include "Drivers/GPU/OpenPL/OpenPL.hpp"

namespace AI {
    using namespace OpenPL;

    Framebuffer framebuffer = {};
    Pipeline pipeline = {};
    Context ctx = {};
    Texture2D texture2_d {};

    static float buf[] = {
        0.3f, -0.3f, 0.0f, 0.0f,
        0.9f, -0.3f, 1.0f, 0.0f,
        0.9f,  0.3f, 1.0f, 1.0f,

        0.3f, -0.3f, 0.0f, 0.0f,
        0.9f,  0.3f, 1.0f, 1.0f,
        0.3f,  0.3f, 0.0f, 1.0f
    };

    void main(int argc, char **argv) {
        MNISTDataset mnist_dataset;
        mnist_dataset.Open("/train-images.idx3-ubyte", "/train-labels.idx1-ubyte");
        setup_window(480, 360);
        NeuralNetwork net;

        net.Initialize(784);
        net.Add_layer(16, ActivationType::ReLU);
        net.Add_layer(16, ActivationType::ReLU);
        net.Add_layer(10, ActivationType::Softmax);

        std::random rng(2137);

        MNISTSample sample;
        mnist_dataset.GetSample(mnist_dataset.size()-100, sample);
        std::vector<float> input;
        input.resize(784);
        for (int i = 0; i < input.size(); i++)
            input[i] = (float)sample.pixels[i] / 255.0f;

        auto output = net.Predict(input);
        if (!output) return;

        for (int o = 0; o < output->size(); o++) {
            std::printf("%u&7=&e%f &7| ", std::Output::std_out, o, output->at(o));
        }


        texture2_d.texture = sample.pixels;
        texture2_d.width = 28;
        texture2_d.height = 28;
        ctx.set_vertex_attr_type(0, AttributeType::ATTR_VEC2); // Position
        ctx.set_vertex_attr_type(1, AttributeType::ATTR_VEC2); // UV
        ctx.bind_vertex_buffer(reinterpret_cast<uint8_t *>(buf), 6);
        std::printf("&aOutputs:\n");
        ctx.Clear(0x303030);
        ctx.Draw(PrimitiveType::TRIANGLES, 0, 6);

        sys_openPL(&ctx, GL_SWAP);
        sys_sleep(2000);
    }

    void setup_window(const int width, const int height) {
        pipeline.Vertex_shader = vshader;
        pipeline.Fragment_shader = frshader;
        pipeline.near_plane = 0.05f;
        pipeline.far_plane = 1000.0f;
        pipeline.cull_mode = CullingMode::NONE;
        ctx.bind_pipeline(pipeline);

        framebuffer = ctx.create_framebuffer(width, height);
        ctx.bind_framebuffer(framebuffer);
    }
}
